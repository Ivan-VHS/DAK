package ai.duckos.beelzebub;

import javax.swing.*;
import javax.swing.border.EmptyBorder;
import java.awt.*;
import java.io.IOException;
import java.util.List;
import java.util.function.Consumer;

/** Unified BAV firewall workbench. All privileged changes require a direct operator action. */
@SuppressWarnings("serial")
final class FirewallPage extends JPanel {
    private static final Color BLACK = new Color(8, 8, 8);
    private static final Color PANEL = new Color(21, 21, 21);
    private static final Color RAISED = new Color(36, 36, 36);
    private static final Color YELLOW = new Color(255, 212, 0);
    private static final Color WHITE = Color.WHITE;
    private static final Color MUTED = new Color(166, 166, 166);
    private static final Color BORDER = new Color(58, 58, 58);
    private static final Color GREEN = new Color(117, 214, 151);
    private static final Color RED = new Color(255, 111, 111);

    private final FirewallService service = new FirewallService();
    private final Consumer<String> audit;
    private final DefaultListModel<FirewallService.Rule> ruleModel = new DefaultListModel<>();
    private final JList<FirewallService.Rule> ruleList = new JList<>(ruleModel);
    private final JLabel hostState = label("Проверка nftables…", 13, YELLOW);
    private final JLabel nativeState = label("UDP HOOK · NIC ОТСУТСТВУЕТ", 12, YELLOW);
    private final JLabel ruleCount = label("0", 25, WHITE);
    private final JTextArea activity = new JTextArea(5, 40);
    private final JTextField addressInput = new JTextField();
    private final JTextField portInput = new JTextField();
    private final JComboBox<String> protocolInput = new JComboBox<>(new String[]{"TCP", "UDP"});
    private final JButton addAddressButton = button("Добавить IP", false);
    private final JButton addPortButton = button("Добавить порт", false);
    private final JButton removeButton = button("Удалить правило", false);
    private final JButton checkButton = button("Проверить с авторизацией", false);
    private final JButton applyButton = button("Применить правила", true);
    private final JButton disableButton = button("Отключить правила BAV", false);
    private boolean busy;
    private boolean policyReady;

    FirewallPage(Consumer<String> audit) {
        this.audit = audit == null ? ignored -> { } : audit;
        setBackground(BLACK);
        setBorder(new EmptyBorder(22, 24, 22, 24));
        setLayout(new BorderLayout(0, 16));
        loadPolicy();
        build();
        refreshStatus(false);
    }

    private void loadPolicy() {
        try {
            service.loadPolicy();
            policyReady = true;
            refreshRules();
        } catch (IOException | RuntimeException error) {
            policyReady = false;
            hostState.setText("ОШИБКА ЛОКАЛЬНОЙ ПОЛИТИКИ");
            hostState.setForeground(RED);
            write("Политика firewall не загружена: " + message(error));
        }
    }

    private void build() {
        JPanel header = new JPanel(new BorderLayout(12, 0));
        header.setOpaque(false);
        JPanel title = new JPanel(new GridLayout(2, 1, 0, 5));
        title.setOpaque(false);
        title.add(label("NETWORK DEFENDER", 20, WHITE));
        title.add(label("Единый сетевой экран в составе Beelzebub AV", 12, MUTED));
        header.add(title, BorderLayout.WEST);
        header.add(new ShieldMark(), BorderLayout.EAST);
        add(header, BorderLayout.NORTH);

        JPanel main = new JPanel(new BorderLayout(0, 14));
        main.setOpaque(false);
        JPanel dashboard = new JPanel(new GridLayout(1, 3, 12, 0));
        dashboard.setOpaque(false);
        dashboard.add(statusCard("LINUX NFTABLES", hostState, "Отдельная таблица BAV"));
        dashboard.add(statusCard("ФИЛЬТР ЯДРА DAK", nativeState, "IPv4 policy core собран; драйвер и IPC ещё не интегрированы"));
        dashboard.add(statusCard("ЛОКАЛЬНЫЕ ПРАВИЛА", ruleCount, "Сохранённая политика BAV"));
        main.add(dashboard, BorderLayout.NORTH);

        JPanel workbench = new JPanel(new GridLayout(1, 2, 12, 0));
        workbench.setOpaque(false);
        workbench.add(ruleEditor());
        workbench.add(ruleCatalogue());

        JPanel lower = new JPanel(new BorderLayout(0, 8));
        lower.setOpaque(false);
        lower.add(label("ЖУРНАЛ ДЕЙСТВИЙ", 10, YELLOW), BorderLayout.NORTH);
        activity.setEditable(false);
        activity.setLineWrap(true);
        activity.setWrapStyleWord(true);
        activity.setBackground(PANEL);
        activity.setForeground(MUTED);
        activity.setCaretColor(YELLOW);
        activity.setFont(new Font(Font.MONOSPACED, Font.PLAIN, 11));
        activity.setBorder(new EmptyBorder(10, 12, 10, 12));
        lower.add(new JScrollPane(activity), BorderLayout.CENTER);

        JPanel center = new JPanel(new BorderLayout(0, 14));
        center.setOpaque(false);
        center.add(workbench, BorderLayout.CENTER);
        center.add(lower, BorderLayout.SOUTH);
        main.add(center, BorderLayout.CENTER);
        add(main, BorderLayout.CENTER);

        JPanel footer = new JPanel(new BorderLayout(12, 0));
        footer.setOpaque(false);
        JLabel note = label("BAV управляет только собственной таблицей. Базовая политика — ACCEPT; блокируются только выбранные IP и порты.", 11, MUTED);
        footer.add(note, BorderLayout.CENTER);
        JPanel actions = new JPanel(new FlowLayout(FlowLayout.RIGHT, 8, 0));
        actions.setOpaque(false);
        actions.add(checkButton);
        actions.add(disableButton);
        actions.add(applyButton);
        footer.add(actions, BorderLayout.SOUTH);
        add(footer, BorderLayout.SOUTH);

        addAddressButton.addActionListener(event -> addAddress());
        addPortButton.addActionListener(event -> addPort());
        removeButton.addActionListener(event -> removeRule());
        checkButton.addActionListener(event -> refreshStatus(true));
        applyButton.addActionListener(event -> applyPolicy());
        disableButton.addActionListener(event -> disablePolicy());
        setControlsEnabled(policyReady);
    }

    private JPanel ruleEditor() {
        JPanel panel = card();
        panel.setLayout(new BoxLayout(panel, BoxLayout.Y_AXIS));
        panel.add(label("ПРАВИЛА БЛОКИРОВКИ", 11, YELLOW));
        panel.add(Box.createVerticalStrut(12));
        panel.add(label("IP-АДРЕС", 10, MUTED));
        styleInput(addressInput, "Например: 203.0.113.25");
        panel.add(addressInput);
        panel.add(Box.createVerticalStrut(7));
        addAddressButton.setAlignmentX(Component.LEFT_ALIGNMENT);
        panel.add(addAddressButton);
        panel.add(Box.createVerticalStrut(20));
        panel.add(label("ПОРТ НАЗНАЧЕНИЯ", 10, MUTED));
        JPanel portRow = new JPanel(new BorderLayout(8, 0));
        portRow.setOpaque(false);
        styleInput(portInput, "443");
        protocolInput.setBackground(RAISED);
        protocolInput.setForeground(WHITE);
        protocolInput.setFont(new Font("Segoe UI", Font.BOLD, 12));
        protocolInput.setFocusable(false);
        portRow.add(portInput, BorderLayout.CENTER);
        portRow.add(protocolInput, BorderLayout.EAST);
        portRow.setMaximumSize(new Dimension(Integer.MAX_VALUE, 38));
        portRow.setAlignmentX(Component.LEFT_ALIGNMENT);
        panel.add(portRow);
        panel.add(Box.createVerticalStrut(7));
        addPortButton.setAlignmentX(Component.LEFT_ALIGNMENT);
        panel.add(addPortButton);
        panel.add(Box.createVerticalStrut(18));
        JLabel details = label("IP блокируется на входе и выходе. Порт блокируется по destination port для TCP/UDP в обе стороны. DNS-имена не принимаются.", 11, MUTED);
        details.setAlignmentX(Component.LEFT_ALIGNMENT);
        panel.add(details);
        panel.add(Box.createVerticalGlue());
        JLabel safety = label("Никаких flush ruleset, отключения сети или изменения чужих таблиц.", 11, YELLOW);
        safety.setAlignmentX(Component.LEFT_ALIGNMENT);
        panel.add(safety);
        return panel;
    }

    private JPanel ruleCatalogue() {
        JPanel panel = card();
        panel.setLayout(new BorderLayout(0, 10));
        JPanel title = new JPanel(new BorderLayout());
        title.setOpaque(false);
        title.add(label("СПИСОК ПРАВИЛ", 11, YELLOW), BorderLayout.WEST);
        title.add(label("Черновик до применения", 10, MUTED), BorderLayout.EAST);
        panel.add(title, BorderLayout.NORTH);
        ruleList.setBackground(BLACK);
        ruleList.setForeground(WHITE);
        ruleList.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        ruleList.setFont(new Font("Segoe UI", Font.PLAIN, 12));
        ruleList.setFixedCellHeight(36);
        ruleList.setCellRenderer(new DefaultListCellRenderer() {
            @Override public Component getListCellRendererComponent(JList<?> list, Object value, int index,
                                                                    boolean selected, boolean focus) {
                JLabel item = (JLabel) super.getListCellRendererComponent(list, value, index, selected, focus);
                item.setText(value == null ? "" : value.toString());
                item.setBorder(new EmptyBorder(7, 10, 7, 10));
                item.setBackground(selected ? new Color(58, 49, 0) : BLACK);
                item.setForeground(selected ? YELLOW : WHITE);
                return item;
            }
        });
        panel.add(new JScrollPane(ruleList), BorderLayout.CENTER);
        JPanel bottom = new JPanel(new BorderLayout(8, 0));
        bottom.setOpaque(false);
        bottom.add(label("Правила хранятся локально до применения.", 10, MUTED), BorderLayout.CENTER);
        bottom.add(removeButton, BorderLayout.EAST);
        panel.add(bottom, BorderLayout.SOUTH);
        return panel;
    }

    private JPanel statusCard(String heading, JLabel value, String detail) {
        JPanel card = card();
        card.setLayout(new GridLayout(3, 1, 0, 6));
        card.add(label(heading, 9, YELLOW));
        card.add(value);
        card.add(label(detail, 10, MUTED));
        return card;
    }

    private void addAddress() {
        if (!policyReady || busy) return;
        try {
            FirewallService.Rule rule = service.addAddress(addressInput.getText());
            addressInput.setText("");
            refreshRules();
            write("Добавлено правило: " + rule.display() + ". Для активации нажмите «Применить правила». ");
        } catch (IOException error) {
            showError("IP-правило не добавлено", error);
        }
    }

    private void addPort() {
        if (!policyReady || busy) return;
        try {
            FirewallService.Rule rule = service.addPort((String) protocolInput.getSelectedItem(), portInput.getText());
            portInput.setText("");
            refreshRules();
            write("Добавлено правило: " + rule.display() + ". Для активации нажмите «Применить правила». ");
        } catch (IOException error) {
            showError("Правило порта не добавлено", error);
        }
    }

    private void removeRule() {
        if (!policyReady || busy) return;
        FirewallService.Rule selected = ruleList.getSelectedValue();
        if (selected == null) {
            JOptionPane.showMessageDialog(this, "Сначала выберите правило.", "BAV Firewall", JOptionPane.INFORMATION_MESSAGE);
            return;
        }
        try {
            service.remove(selected);
            refreshRules();
            write("Удалено из локальной политики: " + selected.display() + ". Применённая таблица не меняется до следующего применения.");
        } catch (IOException error) {
            showError("Не удалось изменить политику", error);
        }
    }

    private void refreshRules() {
        ruleModel.clear();
        List<FirewallService.Rule> rules = service.rules();
        for (FirewallService.Rule rule : rules) ruleModel.addElement(rule);
        ruleCount.setText(Integer.toString(rules.size()));
    }

    private void refreshStatus(boolean requestAuthorization) {
        if (busy) return;
        runTask("Проверка nftables…", () -> service.inspect(requestAuthorization), result -> {
            hostState.setText(stateLabel(result.state()));
            hostState.setForeground(stateColor(result.state()));
            write("Состояние nftables: " + result.state() + " · " + result.detail());
        });
    }

    private void applyPolicy() {
        if (!policyReady || busy) return;
        if (service.rules().isEmpty()) {
            JOptionPane.showMessageDialog(this, "Список пуст. Сначала добавьте IP-адрес или TCP/UDP-порт.",
                    "BAV Firewall", JOptionPane.INFORMATION_MESSAGE);
            return;
        }
        int answer = JOptionPane.showConfirmDialog(this,
                "Применить " + service.rules().size() + " правил к Linux nftables?\n\n"
                        + "Будет создана/заменена только таблица inet " + FirewallService.TABLE + ".\n"
                        + "Операция требует административной авторизации. Базовая политика остаётся ACCEPT.",
                "Подтвердить применение firewall", JOptionPane.YES_NO_OPTION, JOptionPane.WARNING_MESSAGE);
        if (answer != JOptionPane.YES_OPTION) return;
        runTask("Применение правил…", service::apply, result -> {
            hostState.setText(stateLabel(result.state()));
            hostState.setForeground(stateColor(result.state()));
            write("FIREWALL APPLY: " + result.state() + " · " + result.detail());
            JOptionPane.showMessageDialog(this, result.detail(), "BAV Firewall", JOptionPane.INFORMATION_MESSAGE);
        });
    }

    private void disablePolicy() {
        if (busy) return;
        int answer = JOptionPane.showConfirmDialog(this,
                "Удалить только таблицу inet " + FirewallService.TABLE + "?\n"
                        + "Остальные таблицы, системные правила и сетевые настройки останутся нетронутыми.",
                "Отключить правила BAV", JOptionPane.YES_NO_OPTION, JOptionPane.WARNING_MESSAGE);
        if (answer != JOptionPane.YES_OPTION) return;
        runTask("Отключение правил BAV…", service::disable, result -> {
            hostState.setText(stateLabel(result.state()));
            hostState.setForeground(stateColor(result.state()));
            write("FIREWALL DISABLE: " + result.state() + " · " + result.detail());
            JOptionPane.showMessageDialog(this, result.detail(), "BAV Firewall", JOptionPane.INFORMATION_MESSAGE);
        });
    }

    private void runTask(String workingText, Task operation, Consumer<FirewallService.Status> success) {
        if (busy) return;
        busy = true;
        setControlsEnabled(false);
        hostState.setText(workingText);
        hostState.setForeground(YELLOW);
        new SwingWorker<FirewallService.Status, Void>() {
            @Override protected FirewallService.Status doInBackground() throws Exception { return operation.run(); }
            @Override protected void done() {
                try { success.accept(get()); }
                catch (Exception error) {
                    Throwable cause = error.getCause() == null ? error : error.getCause();
                    hostState.setText("ОШИБКА ОПЕРАЦИИ");
                    hostState.setForeground(RED);
                    write("FIREWALL ERROR: " + message(cause));
                    JOptionPane.showMessageDialog(FirewallPage.this, message(cause), "BAV Firewall", JOptionPane.ERROR_MESSAGE);
                } finally {
                    busy = false;
                    setControlsEnabled(policyReady);
                }
            }
        }.execute();
    }

    private void setControlsEnabled(boolean enabled) {
        addressInput.setEnabled(enabled && !busy);
        portInput.setEnabled(enabled && !busy);
        protocolInput.setEnabled(enabled && !busy);
        addAddressButton.setEnabled(enabled && !busy);
        addPortButton.setEnabled(enabled && !busy);
        removeButton.setEnabled(enabled && !busy);
        applyButton.setEnabled(enabled && !busy);
        checkButton.setEnabled(!busy);
        disableButton.setEnabled(!busy);
    }

    private void write(String line) {
        activity.append(line + "\n");
        activity.setCaretPosition(activity.getDocument().getLength());
        audit.accept("FIREWALL · " + line);
    }

    private void showError(String title, Exception error) {
        JOptionPane.showMessageDialog(this, message(error), title, JOptionPane.ERROR_MESSAGE);
        write(title + ": " + message(error));
    }

    private static String stateLabel(FirewallService.State state) {
        return switch (state) {
            case ACTIVE -> "АКТИВЕН";
            case INACTIVE -> "ВЫКЛЮЧЕН";
            case NEEDS_AUTH -> "НУЖНА АВТОРИЗАЦИЯ";
            case UNSUPPORTED -> "НЕДОСТУПЕН";
            case CONFLICT -> "КОНФЛИКТ";
            case ERROR -> "ОШИБКА";
        };
    }

    private static Color stateColor(FirewallService.State state) {
        return switch (state) {
            case ACTIVE -> GREEN;
            case INACTIVE -> MUTED;
            case NEEDS_AUTH -> YELLOW;
            case UNSUPPORTED, CONFLICT, ERROR -> RED;
        };
    }

    private static String message(Throwable error) {
        String text = error.getMessage();
        return text == null || text.isBlank() ? error.getClass().getSimpleName() : text;
    }

    private static void styleInput(JTextField input, String placeholder) {
        input.setToolTipText(placeholder);
        input.setFont(new Font("Segoe UI", Font.PLAIN, 12));
        input.setForeground(WHITE);
        input.setCaretColor(YELLOW);
        input.setBackground(BLACK);
        input.setBorder(BorderFactory.createCompoundBorder(BorderFactory.createLineBorder(BORDER),
                new EmptyBorder(9, 10, 9, 10)));
        input.setMaximumSize(new Dimension(Integer.MAX_VALUE, 38));
        input.setAlignmentX(Component.LEFT_ALIGNMENT);
    }

    private static JPanel card() {
        JPanel panel = new JPanel();
        panel.setBackground(PANEL);
        panel.setBorder(BorderFactory.createCompoundBorder(BorderFactory.createLineBorder(BORDER),
                new EmptyBorder(16, 16, 16, 16)));
        return panel;
    }

    private static JLabel label(String text, int size, Color color) {
        JLabel value = new JLabel(text);
        value.setFont(new Font("Segoe UI", Font.PLAIN, size));
        value.setForeground(color);
        return value;
    }

    private static JButton button(String text, boolean primary) {
        JButton value = new JButton(text);
        value.setFont(new Font("Segoe UI", Font.BOLD, 11));
        value.setFocusPainted(false);
        value.setBorder(BorderFactory.createCompoundBorder(BorderFactory.createLineBorder(primary ? YELLOW : BORDER),
                new EmptyBorder(9, 12, 9, 12)));
        value.setBackground(primary ? YELLOW : RAISED);
        value.setForeground(primary ? BLACK : WHITE);
        value.setOpaque(true);
        return value;
    }

    @FunctionalInterface private interface Task { FirewallService.Status run() throws Exception; }

    @SuppressWarnings("serial")
    private static final class ShieldMark extends JPanel {
        ShieldMark() { setOpaque(false); setPreferredSize(new Dimension(68, 68)); }

        @Override protected void paintComponent(Graphics graphics) {
            super.paintComponent(graphics);
            Graphics2D g = (Graphics2D) graphics.create();
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g.translate(4, 2);
            Polygon shield = new Polygon(new int[]{30, 56, 54, 51, 43, 30, 17, 9, 6, 4},
                    new int[]{3, 12, 34, 47, 57, 63, 57, 47, 34, 12}, 10);
            g.setColor(YELLOW);
            g.fillPolygon(shield);
            g.setColor(BLACK);
            g.setStroke(new BasicStroke(3.5f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
            g.drawLine(19, 32, 27, 40);
            g.drawLine(27, 40, 42, 23);
            g.setColor(new Color(255, 255, 255, 100));
            g.setStroke(new BasicStroke(1.2f));
            g.drawLine(30, 8, 30, 57);
            g.dispose();
        }
    }
}
