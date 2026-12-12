import Foundation

struct WalkingReceipt: Codable, Equatable {
    let receiptId: String
    let installationId: String
    let steps: Int
    let totalSteps: Int
    let start: Date
    let end: Date

    var message: [String: Any] {
        [
            "receiptId": receiptId, "installationId": installationId,
            "steps": steps, "totalSteps": totalSteps,
            "start": Int(start.timeIntervalSince1970 * 1000),
            "end": Int(end.timeIntervalSince1970 * 1000)
        ]
    }
}

struct WalkingLedger: Codable, Equatable {
    static let historyWindow: TimeInterval = 7 * 24 * 60 * 60
    let installationId: String
    private(set) var enabledAt: Date?
    private(set) var cursor: Date?
    private(set) var committedTotal = 0
    private(set) var pending: WalkingReceipt?
    private(set) var lastAcknowledgedId: String?

    init(installationId: String = UUID().uuidString) { self.installationId = installationId }
    var enabled: Bool { enabledAt != nil }

    mutating func enable(at now: Date) {
        guard !enabled else { return }
        enabledAt = now
        cursor = now
    }

    func interval(endingAt now: Date) -> DateInterval? {
        guard enabled, pending == nil, let cursor = cursor, now > cursor else { return nil }
        let start = max(cursor, now.addingTimeInterval(-Self.historyWindow))
        return now > start ? DateInterval(start: start, end: now) : nil
    }

    @discardableResult
    mutating func record(steps: Int, interval: DateInterval, receiptId: String = UUID().uuidString) throws -> WalkingReceipt? {
        guard enabled, pending == nil, let cursor = cursor else { throw LedgerError.pendingOrDisabled }
        guard steps >= 0, steps <= 2_000_000, interval.duration > 0,
              interval.start >= cursor,
              interval.end.timeIntervalSince1970.isFinite,
              committedTotal <= 9_000_000_000_000 - steps else { throw LedgerError.invalidResult }
        // No game reward exists for zero steps, so no JavaScript acknowledgement is needed.
        if steps == 0 { self.cursor = interval.end; return nil }
        let receipt = WalkingReceipt(receiptId: receiptId, installationId: installationId,
            steps: steps, totalSteps: committedTotal + steps, start: interval.start, end: interval.end)
        pending = receipt
        return receipt
    }

    @discardableResult
    mutating func acknowledge(_ receiptId: String) -> Bool {
        guard let receipt = pending else { return lastAcknowledgedId == receiptId }
        guard receipt.receiptId == receiptId else { return false }
        cursor = receipt.end
        committedTotal = receipt.totalSteps
        lastAcknowledgedId = receipt.receiptId
        pending = nil
        return true
    }

    enum LedgerError: Error { case pendingOrDisabled, invalidResult }
}
