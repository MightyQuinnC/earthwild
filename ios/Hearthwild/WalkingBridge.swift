import Foundation
import CoreMotion
import WebKit
import UIKit

@MainActor
final class WalkingBridge: NSObject, WKScriptMessageHandler {
    private let pedometer = CMPedometer()
    private let defaults: UserDefaults
    private static let storageKey = "hearthwild.walking-ledger.v1"
    private var ledger: WalkingLedger
    private var queryInFlight = false
    private var requestingPermission = false
    private var foregroundTimer: Timer?
    weak var webView: WKWebView?

    init(defaults: UserDefaults = .standard) {
        self.defaults = defaults
        if let data = defaults.data(forKey: WalkingBridge.storageKey),
           let saved = try? JSONDecoder().decode(WalkingLedger.self, from: data) {
            ledger = saved
        } else { ledger = WalkingLedger() }
        super.init()
    }

    func userContentController(_ userContentController: WKUserContentController, didReceive message: WKScriptMessage) {
        guard message.name == "hearthWalking", message.frameInfo.isMainFrame,
              let url = message.frameInfo.request.url,
              url.scheme == "hearthwild", url.host == "app",
              let body = message.body as? [String: Any],
              let requestId = body["requestId"] as? String, requestId.count <= 100,
              requestId.range(of: "^[A-Za-z0-9:_-]+$", options: .regularExpression) != nil,
              let action = body["action"] as? String else { return }
        switch action {
        case "status": send(requestId: requestId, credit: ledger.pending)
        case "enable": enable(requestId: requestId)
        case "sync": sync(requestId: requestId)
        case "ack":
            guard let receiptId = body["receiptId"] as? String, ledger.acknowledge(receiptId) else {
                send(requestId: requestId, error: "That walking receipt is not pending."); return
            }
            persist()
            send(requestId: requestId)
        default: send(requestId: requestId, error: "That native action is unavailable.")
        }
    }

    func becameActive() {
        foregroundTimer?.invalidate()
        foregroundTimer = Timer.scheduledTimer(withTimeInterval: 20, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.sync() }
        }
        if ledger.enabled { sync() }
    }

    func becameInactive() {
        foregroundTimer?.invalidate()
        foregroundTimer = nil
        // No continuous app execution or background service is required.
        // iOS keeps its system pedometer history; sync reads it when the app returns.
    }

    private var permission: String {
        switch CMPedometer.authorizationStatus() {
        case .authorized: return "authorized"
        case .denied: return "denied"
        case .restricted: return "restricted"
        case .notDetermined: return "notDetermined"
        @unknown default: return "unknown"
        }
    }

    private func enable(requestId: String) {
        guard CMPedometer.isStepCountingAvailable() else {
            send(requestId: requestId, error: "Step counting is not available on this device. Test with a physical iPhone."); return
        }
        if permission == "authorized" {
            ledger.enable(at: Date())
            persist()
            sync(requestId: requestId)
            return
        }
        guard permission == "notDetermined", !requestingPermission else {
            send(requestId: requestId, error: permission == "denied" || permission == "restricted"
                ? "Motion access is off. Allow Motion & Fitness for Hearthwild in iPhone Settings, then try again."
                : "A Motion & Fitness permission request is already open.")
            return
        }
        requestingPermission = true
        let now = Date()
        // This query is initiated only by the explicit Enable walking button.
        pedometer.queryPedometerData(from: now.addingTimeInterval(-1), to: now) { [weak self] _, error in
            Task { @MainActor in
                guard let self = self else { return }
                self.requestingPermission = false
                guard CMPedometer.authorizationStatus() == .authorized else {
                    self.send(requestId: requestId, error: "Motion & Fitness was not allowed. You can keep playing with demo steps.")
                    return
                }
                // The baseline begins after permission: never import pre-consent history.
                self.ledger.enable(at: Date())
                self.persist()
                self.send(requestId: requestId, message: error == nil
                    ? "Walking is enabled. Lock your screen and carry your iPhone; return to collect its recorded steps."
                    : "Motion access is enabled. Walk with your iPhone, then return to sync.")
            }
        }
    }

    func sync(requestId: String? = nil) {
        guard ledger.enabled, permission == "authorized", CMPedometer.isStepCountingAvailable() else {
            send(requestId: requestId); return
        }
        if let pending = ledger.pending {
            send(requestId: requestId, credit: pending); return
        }
        guard !queryInFlight else {
            send(requestId: requestId, message: "An iPhone step sync is already running."); return
        }
        let now = Date()
        guard let interval = ledger.interval(endingAt: now) else { send(requestId: requestId); return }
        queryInFlight = true
        pedometer.queryPedometerData(from: interval.start, to: interval.end) { [weak self] data, error in
            Task { @MainActor in
                guard let self = self else { return }
                self.queryInFlight = false
                guard error == nil, let data = data else {
                    self.send(requestId: requestId, error: "The iPhone could not read steps yet. Your walking checkpoint is unchanged; sync again later.")
                    return
                }
                do {
                    let receipt = try self.ledger.record(steps: data.numberOfSteps.intValue, interval: interval)
                    self.persist() // Pending receipt exists durably before any game callback.
                    self.send(requestId: requestId, credit: receipt,
                        message: receipt == nil ? "Your iPhone is up to date. No new steps this time." : nil)
                } catch {
                    self.send(requestId: requestId, error: "The step result could not be saved. No walking checkpoint was advanced.")
                }
            }
        }
    }

    private func persist() {
        if let data = try? JSONEncoder().encode(ledger) { defaults.set(data, forKey: WalkingBridge.storageKey) }
    }

    private func send(requestId: String? = nil, credit: WalkingReceipt? = nil, message: String? = nil, error: String? = nil) {
        let available = CMPedometer.isStepCountingAvailable()
        var payload: [String: Any] = [
            "status": error == nil ? (ledger.enabled && permission == "authorized" ? "enabled" : "disabled") : "error",
            "available": available, "enabled": ledger.enabled && permission == "authorized",
            "permission": permission, "platform": "ios",
            "installationId": ledger.installationId, "totalSteps": ledger.committedTotal,
            "historyDays": 7,
            "message": message ?? (!available
                ? "Step counting is not available on this device. Test walking with a physical iPhone, or use demo steps."
                : permission == "denied" || permission == "restricted"
                ? "Motion access is off. Allow Motion & Fitness for Hearthwild in iPhone Settings to resume step syncing."
                : ledger.enabled && permission == "authorized"
                ? "iPhone steps sync when you return, including walking with the screen locked. Up to seven days of history is available."
                : "Enable Motion & Fitness to credit future iPhone steps, including walks with the screen locked.")
        ]
        if let requestId = requestId { payload["requestId"] = requestId }
        if let credit = credit { payload["credit"] = credit.message }
        if let error = error { payload["error"] = error; payload["message"] = error }
        guard let json = try? JSONSerialization.data(withJSONObject: payload),
              let literal = String(data: json, encoding: .utf8) else { return }
        webView?.evaluateJavaScript("window.dispatchEvent(new CustomEvent('hearthwild:native-walking',{detail:" + literal + "}));", completionHandler: nil)
    }
}
