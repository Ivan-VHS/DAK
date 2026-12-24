package ai.duckos.beelzebub;

import javax.swing.SwingUtilities;
import java.awt.Component;
import java.awt.Container;
import java.util.concurrent.atomic.AtomicInteger;

/** Headless construction test for the integrated firewall workbench. */
public final class FirewallPageSelfTest {
    private FirewallPageSelfTest() {}

    public static void main(String[] args) throws Exception {
        System.setProperty("java.awt.headless", "true");
        AtomicInteger auditEvents = new AtomicInteger();
        SwingUtilities.invokeAndWait(() -> {
            FirewallPage page = new FirewallPage(ignored -> auditEvents.incrementAndGet());
            check(page.getComponentCount() == 3, "firewall page should compose header, workbench and footer");
            check(containsText(page, "NETWORK DEFENDER"), "integrated firewall title should be visible");
            check(containsText(page, "ФИЛЬТР ЯДРА DAK"), "native DAK boundary should be disclosed");
        });
        check(auditEvents.get() == 0, "page construction should not mutate the firewall or create audit actions");
        System.out.println("BAV firewall page tests passed.");
    }

    private static boolean containsText(Component component, String text) {
        if (component instanceof javax.swing.JLabel label && label.getText().contains(text)) return true;
        if (component instanceof javax.swing.AbstractButton button && button.getText().contains(text)) return true;
        if (component instanceof Container container) {
            for (Component child : container.getComponents()) if (containsText(child, text)) return true;
        }
        return false;
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
