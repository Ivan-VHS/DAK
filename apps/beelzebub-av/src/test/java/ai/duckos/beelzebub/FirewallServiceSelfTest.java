package ai.duckos.beelzebub;

import java.io.IOException;
import java.util.Set;

public final class FirewallServiceSelfTest {
    private FirewallServiceSelfTest() {}

    public static void main(String[] args) throws Exception {
        addressValidation();
        portValidation();
        ruleRendering();
        System.out.println("BAV firewall policy tests passed.");
    }

    private static void addressValidation() throws Exception {
        equal("203.0.113.9", FirewallService.normalizeAddress("203.0.113.9"));
        equal("192.168.1.20", FirewallService.normalizeAddress("192.168.1.20"));
        check(FirewallService.normalizeAddress("2001:db8::10").contains(":"), "IPv6 address should be retained");
        rejects(() -> FirewallService.normalizeAddress("localhost"), "DNS names must not be accepted");
        rejects(() -> FirewallService.normalizeAddress("127.0.0.1"), "loopback must not be blocked");
        rejects(() -> FirewallService.normalizeAddress("0.0.0.0"), "unspecified IPv4 must not be blocked");
        rejects(() -> FirewallService.normalizeAddress("224.0.0.1"), "multicast IPv4 must not be blocked");
        rejects(() -> FirewallService.normalizeAddress("192.168.001.1"), "ambiguous IPv4 octets must be rejected");
        rejects(() -> FirewallService.normalizeAddress("2001:db8::1%eth0"), "IPv6 zone suffixes must be rejected");
    }

    private static void portValidation() throws Exception {
        equal(443, FirewallService.parsePort("443"));
        equal(65535, FirewallService.parsePort("65535"));
        rejects(() -> FirewallService.parsePort("0"), "port zero must be rejected");
        rejects(() -> FirewallService.parsePort("65536"), "out-of-range ports must be rejected");
        rejects(() -> FirewallService.parsePort("22; flush ruleset"), "nft syntax must not enter a port field");
    }

    private static void ruleRendering() {
        Set<FirewallService.Rule> rules = Set.of(
                new FirewallService.Rule("ip4", "203.0.113.9"),
                new FirewallService.Rule("ip6", "2001:db8::10"),
                new FirewallService.Rule("tcp", "443"),
                new FirewallService.Rule("udp", "5353")
        );
        String initial = FirewallService.renderNftScript(rules, false);
        check(initial.contains("table inet " + FirewallService.TABLE), "owned table must be created");
        check(initial.contains(FirewallService.OWNER_MARKER), "ownership marker must be present");
        check(initial.contains("policy accept"), "base-chain policy must remain accept");
        check(initial.contains("ip saddr @blocked_v4"), "inbound IPv4 filter must be present");
        check(initial.contains("ip daddr @blocked_v4"), "outbound IPv4 filter must be present");
        check(initial.contains("add element inet " + FirewallService.TABLE + " blocked_tcp_ports { 443 }"), "TCP port must be added");
        check(initial.contains("add element inet " + FirewallService.TABLE + " blocked_udp_ports { 5353 }"), "UDP port must be added");
        check(!initial.contains("delete table"), "initial install must not delete existing tables");

        String replacement = FirewallService.renderNftScript(rules, true);
        check(replacement.startsWith("delete table inet " + FirewallService.TABLE), "replacement must target only the owned table");
        check(!replacement.contains("flush ruleset"), "the complete system ruleset must never be flushed");
    }

    private static void rejects(ThrowingAction action, String message) throws Exception {
        try {
            action.run();
            throw new AssertionError(message);
        } catch (IOException expected) {
            // Expected validation rejection.
        }
    }

    private static void equal(Object expected, Object actual) {
        if (!expected.equals(actual)) throw new AssertionError("Expected " + expected + ", got " + actual);
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    @FunctionalInterface private interface ThrowingAction { void run() throws Exception; }
}
