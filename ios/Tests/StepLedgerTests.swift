import Foundation

@main
struct StepLedgerTests {
    static func main() throws {
        let baseline = Date(timeIntervalSince1970: 2_000_000)
        let later = baseline.addingTimeInterval(600)
        var ledger = WalkingLedger(installationId: "11111111-2222-4333-8444-555555555555")
        assert(!ledger.enabled && ledger.interval(endingAt: later) == nil)
        ledger.enable(at: baseline)
        assert(ledger.cursor == baseline && ledger.committedTotal == 0)
        ledger.enable(at: later)
        assert(ledger.cursor == baseline, "Repeated enabling must not reset an earned interval.")
        let interval = ledger.interval(endingAt: later)!
        let receipt = try ledger.record(steps: 400, interval: interval, receiptId: "receipt-1")!
        assert(ledger.cursor == baseline && ledger.committedTotal == 0)
        assert(receipt.totalSteps == 400 && receipt.steps == 400)
        assert(ledger.pending == receipt && ledger.interval(endingAt: later.addingTimeInterval(600)) == nil)
        assert(!ledger.acknowledge("not-this-receipt"))
        assert(ledger.pending == receipt)
        let data = try JSONEncoder().encode(ledger)
        var restarted = try JSONDecoder().decode(WalkingLedger.self, from: data)
        assert(restarted.pending == receipt, "Relaunch must retry the exact pending receipt.")
        assert(restarted.acknowledge(receipt.receiptId))
        assert(restarted.cursor == later && restarted.committedTotal == 400 && restarted.pending == nil)
        assert(restarted.acknowledge(receipt.receiptId), "A duplicate acknowledgement is harmless.")
        assert(restarted.committedTotal == 400)
        let secondInterval = restarted.interval(endingAt: later.addingTimeInterval(600))!
        let second = try restarted.record(steps: 125, interval: secondInterval, receiptId: "receipt-2")!
        assert(second.totalSteps == 525 && second.steps == 125)
        assert(restarted.acknowledge(second.receiptId) && restarted.committedTotal == 525)
        let noSteps = restarted.interval(endingAt: later.addingTimeInterval(1200))!
        let emptyReceipt = try restarted.record(steps: 0, interval: noSteps)
        assert(emptyReceipt == nil)
        assert(restarted.cursor == noSteps.end && restarted.committedTotal == 525)
        let weekLater = baseline.addingTimeInterval(WalkingLedger.historyWindow * 2)
        let limited = restarted.interval(endingAt: weekLater)!
        assert(limited.start == weekLater.addingTimeInterval(-WalkingLedger.historyWindow))
        assert(restarted.interval(endingAt: baseline) == nil, "A backwards clock must not reset the checkpoint.")
        do {
            _ = try restarted.record(steps: -1, interval: limited)
            assertionFailure("Negative steps must be rejected.")
        } catch {}
        assert(restarted.pending == nil && restarted.committedTotal == 525)
        assert(receipt.message["start"] as? Int == Int(baseline.timeIntervalSince1970 * 1000))
        print("Step ledger checks passed: consent baseline, history window, retry, cumulative totals, ACK, zero steps, invalid results, and clock rollback.")
    }
}
