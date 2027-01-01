package ai.duckos.beelzebub;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collection;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Immutable Aho-Corasick index for exact byte-pattern signatures. */
final class BytePatternMatcher {
    record PatternEntry(String hex, byte[] bytes, String label, String severity) { }
    record Match(String label, String severity) { }

    private static final class Node {
        final Map<Integer, Node> next = new LinkedHashMap<>();
        final List<Match> outputs = new ArrayList<>();
        Node failure;
    }

    private final Node root = new Node();

    BytePatternMatcher(Collection<PatternEntry> patterns) {
        root.failure = root;
        long states = 1;
        for (PatternEntry pattern : patterns) {
            if (pattern.bytes() == null || pattern.bytes().length < 2 || pattern.bytes().length > 128) {
                throw new IllegalArgumentException("byte-pattern length is outside the supported range");
            }
            Node current = root;
            for (byte value : pattern.bytes()) {
                int octet = Byte.toUnsignedInt(value);
                Node next = current.next.get(octet);
                if (next == null) {
                    if (++states > 65_536L) {
                        throw new IllegalArgumentException("byte-pattern automaton exceeds 65,536 states");
                    }
                    next = new Node();
                    current.next.put(octet, next);
                }
                current = next;
            }
            current.outputs.add(new Match(pattern.label(), pattern.severity()));
        }
        buildFailureLinks();
    }

    Scanner newScanner() { return new Scanner(root); }

    private void buildFailureLinks() {
        ArrayDeque<Node> queue = new ArrayDeque<>();
        for (Node child : root.next.values()) {
            child.failure = root;
            queue.addLast(child);
        }
        while (!queue.isEmpty()) {
            Node parent = queue.removeFirst();
            for (Map.Entry<Integer, Node> edge : parent.next.entrySet()) {
                int octet = edge.getKey();
                Node child = edge.getValue();
                Node fallback = parent.failure;
                while (fallback != root && !fallback.next.containsKey(octet)) {
                    fallback = fallback.failure;
                }
                child.failure = fallback.next.getOrDefault(octet, root);
                child.outputs.addAll(child.failure.outputs);
                queue.addLast(child);
            }
        }
    }

    static final class Scanner {
        private final Node root;
        private Node state;
        private Match firstMatch;

        private Scanner(Node root) {
            this.root = root;
            this.state = root;
        }

        void feed(byte[] data, int offset, int length) {
            if (firstMatch != null) return;
            if (data == null || offset < 0 || length < 0 || offset > data.length - length) {
                throw new IllegalArgumentException("invalid byte-pattern input range");
            }
            for (int index = offset; index < offset + length; index++) {
                int octet = Byte.toUnsignedInt(data[index]);
                while (state != root && !state.next.containsKey(octet)) {
                    state = state.failure;
                }
                state = state.next.getOrDefault(octet, root);
                if (!state.outputs.isEmpty()) {
                    firstMatch = state.outputs.get(0);
                    return;
                }
            }
        }

        Match match() { return firstMatch; }
    }
}
