package ai.duckos.beelzebub;

import ai.duckos.beelzebub.context.ContextClassifier;

import javax.swing.*;
import javax.swing.filechooser.FileNameExtensionFilter;
import java.awt.*;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.ByteBuffer;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.BufferedReader;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;
import java.time.Duration;

final class BeelzebubAV {
    // Theme tokens are mutable so all three visual directions share the same functional UI.
    private static Color BLACK = new Color(8,8,8), PANEL = new Color(21,21,21),
            RAISED = new Color(36,36,36), YELLOW = new Color(255,212,0),
            WHITE = Color.WHITE, MUTED = new Color(166,166,166), BORDER = new Color(58,58,58);

    private record ModuleInfo(String name, String status, String summary, String details, String page) {}
    private static final List<ModuleInfo> MODULES = List.of(
            new ModuleInfo("Сканирование по запросу", "AVAILABLE", "Локальная проверка файлов и каталогов",
                    "Рекурсивное пользовательское сканирование, SHA-256, EICAR и ограниченные эвристики. Охват ограничен правилами и бюджетами сканера; отсутствие совпадений не равно гарантии полной защиты.", "scanner"),
            new ModuleInfo("Защита в реальном времени", "LIMITED", "Наблюдение только за выбранными каталогами",
                    "Live Guard использует Java WatchService для выбранных папок. Он может пропускать кратковременные события и не является системным файловым фильтром или гарантированным перехватом запуска.", "guard"),
            new ModuleInfo("Поведенческий анализ", "ADVISORY", "Контракт оценки событий без автоматического принуждения",
                    "В DAK присутствует ограниченный C11-контракт оценки риска и авторизации. Он advisory-only: не блокирует процессы, не останавливает файлы и не подключён как полноценный endpoint-поведенческий движок.", null),
            new ModuleInfo("Карантин / восстановление", "AVAILABLE", "Обратимая изоляция с проверкой восстановления",
                    "Карантин доступен как отдельное подтверждаемое действие. Восстановление проверяет целостность и не должно перезаписывать существующий файл. Автоматическое удаление находок не используется.", "quarantine"),
            new ModuleInfo("Веб / антифишинг", "NOT_IMPLEMENTED", "Сетевой фильтр и проверка URL не подключены",
                    "Нет активного системного DNS/HTTP-фильтра, браузерного адаптера или проверенной репутационной базы. Этот пункт отображается как незавершённый и не заявляется как действующая защита.", null),
            new ModuleInfo("Почта / вложения", "NOT_IMPLEMENTED", "Почтовые клиенты и обработчики вложений не подключены",
                    "Нет интеграции с почтовым клиентом, транспортным шлюзом или проверкой вложений до открытия. Проверка файла вручную через сканер не заменяет почтовую защиту.", null),
            new ModuleInfo("USB-контроль", "NOT_IMPLEMENTED", "Политики съёмных устройств не подключены",
                    "Нет системного адаптера обнаружения и блокировки USB-носителей, политики VID/PID или проверки до монтирования. Наличие отдельного сканера не означает контроль устройств.", null),
            new ModuleInfo("Сигнатуры / обновление баз", "LIMITED", "Поддерживается ручной импорт локальных индикаторов",
                    "Можно импортировать пользовательский список SHA-256. Ручные импорты не аутентифицированы издателем; автоматическое обновление и активация подписанных BAV-бандлов пока не реализованы.", "signatures"),
            new ModuleInfo("Антируткит / целостность", "NOT_IMPLEMENTED", "Проверка ядра и загрузочной цепочки не подключена",
                    "Нет активного kernel-сенсора, проверки памяти ядра, драйверов, EFI/MBR или гарантированного обнаружения руткитов.", null),
            new ModuleInfo("Тихий / игровой режим", "NOT_IMPLEMENTED", "Планировщик фоновой нагрузки не подключён",
                    "Нет системного профиля, который координирует фоновые задачи с полноэкранными приложениями. Критическая защита не должна отключаться ради игрового режима.", null),
            new ModuleInfo("Песочница", "NOT_IMPLEMENTED", "Изоляция запуска недоверенных программ не подключена",
                    "Нет подтверждённого контейнера с ограничениями процессов, сети и файловой системы. BAV не запускает неизвестные файлы для проверки.", null),
            new ModuleInfo("Антишифровальщик", "NOT_IMPLEMENTED", "Защита от массового шифрования не подключена",
                    "Нет системного поведенческого сенсора и подтверждённого механизма остановки процесса и восстановления пользовательских данных.", null),
            new ModuleInfo("Контроль автозапуска", "NOT_IMPLEMENTED", "Мониторинг точек закрепления не подключён",
                    "Нет системного мониторинга автозагрузки, служб и планировщика задач с проверкой новых записей.", null)
    );

    private final JFrame frame = new JFrame("BAV · DAK Security");
    private final CardLayout pageLayout = new CardLayout();
    private final JPanel pages = new JPanel(pageLayout);
    private final JLabel state = label("READY · Локальный движок", 12, YELLOW);
    private final JLabel files = label("0", 26, WHITE), detections = label("0", 26, YELLOW), indicators = label("0", 26, WHITE);
    private final JLabel selectedPath = label("Папка не выбрана", 12, MUTED);
    private final JLabel liveState = label("Наблюдение выключено", 13, MUTED);
    private final JLabel progressText = label("Ожидание сканирования", 12, MUTED);
    private final JProgressBar progress = new JProgressBar();
    private final JTextArea log = new JTextArea();
    private final DefaultListModel<ScanResult.Finding> findingModel = new DefaultListModel<>();
    private final JList<ScanResult.Finding> findingList = new JList<>(findingModel);
    private final DefaultListModel<QuarantineService.Entry> quarantineModel = new DefaultListModel<>();
    private final JList<QuarantineService.Entry> quarantineList = new JList<>(quarantineModel);
    private JTextArea intelOutput;
    private JTextArea contextOutput;
    private JTextArea multiEngineOutput;
    private JLabel multiEngineStatus;
    private JTextField repositoryRootField;
    private JTextField pythonExecutableField;
    private JTextArea repositoryAuditOutput;
    private JLabel repositoryAuditStatus;
    private boolean repositoryAuditRunning;
    private JTextField multiTargetField;
    private JTextField hashDbField;
    private JTextField hashSignatureField;
    private JTextField hashPublicKeyField;
    private JTextField yaraBinaryField;
    private JTextField yaraRulesField;
    private JTextField encryptedQuarantineField;
    private JTextField quarantineKeyField;
    private JTextField auditLogField;
    private JTextField clamdPortField;
    private JCheckBox encryptedQuarantineEnabled;
    private boolean multiEngineRunning;
    private final ContextClassifier contextClassifier;
    private final ExecutorService workers = Executors.newFixedThreadPool(2, task -> {
        Thread thread = new Thread(task, "beelzebub-av-worker"); thread.setDaemon(true); return thread;
    });
    private final AtomicBoolean cancelled = new AtomicBoolean(false);
    private final SignatureCatalog signatures;
    private final ScannerEngine engine;
    private final QuarantineService quarantine;
    private final ScanWatcher watcher;
    private Path directory;
    private boolean scanning;

    static void open() {
        SwingUtilities.invokeLater(() -> {
            try { new BeelzebubAV().show(); }
            catch (Exception error) { JOptionPane.showMessageDialog(null, error.getMessage(), "BAV", JOptionPane.ERROR_MESSAGE); }
        });
    }

    private BeelzebubAV() throws Exception {
        try (InputStream catalog = BeelzebubAV.class.getResourceAsStream("/defense-context.v1.tsv")) {
            if (catalog == null) {
                throw new IllegalStateException("BAV context catalog is missing from the application package.");
            }
            contextClassifier = ContextClassifier.load(catalog);
        }
        signatures = new SignatureCatalog();
        engine = new ScannerEngine(signatures);
        quarantine = new QuarantineService();
        watcher = new ScanWatcher(engine, finding -> SwingUtilities.invokeLater(() -> {
            detections.setText(Integer.toString(Integer.parseInt(detections.getText()) + 1));
            append("LIVE · " + finding.severity() + " · " + finding.path() + " · " + finding.reason());
            state.setText("ALERT · Найден объект для проверки");
        }));
        UIManager.setLookAndFeel(UIManager.getSystemLookAndFeelClassName());
        themeSelector.setToolTipText("Визуальная тема: Brutalist Core / Neon Glass / Nature Tech");
        themeSelector.setFont(new Font("Segoe UI", Font.BOLD, 11));
        themeSelector.setFocusable(false);
        themeSelector.addActionListener(event -> {
            String selected = (String) themeSelector.getSelectedItem();
            if (selected == null || selected.equals(activeTheme)) return;
            activeTheme = selected;
            applyThemePalette();
            pages.removeAll();
            build();
            frame.revalidate();
            frame.repaint();
        });
        frame.setDefaultCloseOperation(WindowConstants.DO_NOTHING_ON_CLOSE);
        frame.addWindowListener(new java.awt.event.WindowAdapter() {
            @Override public void windowClosing(java.awt.event.WindowEvent event) { close(); }
        });
        frame.setMinimumSize(new Dimension(920,620));
        frame.setSize(1160,740);
        frame.setLocationRelativeTo(null);
        build();
        refreshQuarantine();
        indicators.setText(Integer.toString(signatures.size()));
    }

    private void show() { frame.setVisible(true); }

    private void build() {
        pages.removeAll();
        JPanel root = new JPanel(new BorderLayout()); root.setBackground(BLACK);
        JPanel sidebar = new JPanel(); sidebar.setBackground(PANEL); sidebar.setPreferredSize(new Dimension(218,0));
        sidebar.setBorder(BorderFactory.createMatteBorder(0,0,0,1,BORDER));
        sidebar.setLayout(new BoxLayout(sidebar,BoxLayout.Y_AXIS));
        JPanel brand = new JPanel(new BorderLayout(12,0)); brand.setOpaque(false);
        brand.setBorder(BorderFactory.createEmptyBorder(24,18,28,18));
        brand.add(new Mark(),BorderLayout.WEST);
        JPanel brandText = new JPanel(new GridLayout(2,1)); brandText.setOpaque(false);
        brandText.add(label("BAV",16,WHITE)); brandText.add(label("DAK SECURITY",9,MUTED));
        brand.add(brandText,BorderLayout.CENTER); sidebar.add(brand);
        nav(sidebar,"OVERVIEW","overview"); nav(sidebar,"MODULES · 13","modules"); nav(sidebar,"SCANNER","scanner");
        nav(sidebar,"LIVE GUARD","guard"); nav(sidebar,"QUARANTINE","quarantine"); nav(sidebar,"SIGNATURES","signatures");
        nav(sidebar,"DEFENDER MAP","defender"); nav(sidebar,"CONTEXT REVIEW","context");
        nav(sidebar,"MULTI-ENGINE","multi-engine"); nav(sidebar,"REPOSITORY AUDIT","repository-audit");
        nav(sidebar,"HONEYPOT INTEL","intel");
        sidebar.add(Box.createVerticalGlue());
        JPanel footer = new JPanel(new GridLayout(2,1,0,6)); footer.setOpaque(false);
        footer.setBorder(BorderFactory.createEmptyBorder(18,18,22,18));
        footer.add(label("JAVA 21 · LOCAL ENGINE",9,MUTED)); footer.add(label("MORA BLACK / WHITE / DUCK YELLOW",8,YELLOW)); sidebar.add(footer);

        JPanel header = new JPanel(new BorderLayout()); header.setBackground(BLACK);
        header.setBorder(BorderFactory.createEmptyBorder(20,26,16,26));
        JPanel heading = new JPanel(new GridLayout(2,1,0,5)); heading.setOpaque(false);
        heading.add(label("BAV SECURITY CENTER",22,WHITE));
        heading.add(label("Endpoint protection · локальное сканирование",12,MUTED));
        header.add(heading,BorderLayout.WEST); header.add(state,BorderLayout.EAST);
        pages.add(overview(),"overview"); pages.add(modulesPage(),"modules"); pages.add(scanner(),"scanner"); pages.add(guard(),"guard");
        pages.add(quarantinePage(),"quarantine"); pages.add(signaturesPage(),"signatures"); pages.add(intelPage(),"intel");
        root.add(sidebar,BorderLayout.WEST); root.add(header,BorderLayout.NORTH); root.add(pages,BorderLayout.CENTER);
        frame.setContentPane(root);
    }

    private void applyThemePalette() {
        switch (activeTheme) {
            case "NEON GLASS" -> {
                BLACK = new Color(6, 12, 25);
                PANEL = new Color(15, 25, 47);
                RAISED = new Color(28, 45, 78);
                YELLOW = new Color(54, 224, 216);
                WHITE = new Color(237, 246, 255);
                MUTED = new Color(155, 178, 211);
                BORDER = new Color(76, 88, 150);
            }
            case "NATURE TECH" -> {
                BLACK = new Color(9, 31, 21);
                PANEL = new Color(22, 53, 35);
                RAISED = new Color(37, 76, 48);
                YELLOW = new Color(224, 195, 79);
                WHITE = new Color(240, 241, 220);
                MUTED = new Color(174, 194, 153);
                BORDER = new Color(67, 104, 68);
            }
            default -> {
                BLACK = new Color(8, 8, 8);
                PANEL = new Color(21, 21, 21);
                RAISED = new Color(36, 36, 36);
                YELLOW = new Color(255, 212, 0);
                WHITE = Color.WHITE;
                MUTED = new Color(166, 166, 166);
                BORDER = new Color(58, 58, 58);
            }
        }

        // These controls are long-lived fields shared across rebuilt theme pages.
        state.setForeground(YELLOW);
        files.setForeground(WHITE);
        detections.setForeground(YELLOW);
        indicators.setForeground(WHITE);
        selectedPath.setForeground(MUTED);
        liveState.setForeground(MUTED);
        progressText.setForeground(MUTED);
        progress.setForeground(YELLOW);
        progress.setBackground(RAISED);
        log.setBackground(BLACK);
        log.setForeground(MUTED);
        findingList.setBackground(PANEL);
        findingList.setForeground(WHITE);
        quarantineList.setBackground(PANEL);
        quarantineList.setForeground(WHITE);
    }

    private void nav(JPanel sidebar,String text,String page) {
        JButton button=button(text,false); button.setHorizontalAlignment(SwingConstants.LEFT);
        button.setMaximumSize(new Dimension(210,46));
        button.addActionListener(event->pageLayout.show(pages,page)); sidebar.add(button);
    }

    private JPanel overview() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,20));
        JPanel intro=new JPanel(new BorderLayout(18,0)); intro.setOpaque(false);
        JPanel copy=new JPanel(new GridLayout(3,1,0,8)); copy.setOpaque(false);
        copy.add(label("Ваши файлы. Под вашим контролем.",23,WHITE));
        copy.add(label("Потоковая проверка, локальные индикаторы и обратимый карантин.",13,MUTED));
        copy.add(label("Без скрытых удалений и отправки файлов в облако.",12,YELLOW));
        intro.add(copy,BorderLayout.CENTER); intro.add(new Mark(),BorderLayout.EAST); panel.add(intro,BorderLayout.NORTH);
        JPanel metrics=new JPanel(new GridLayout(2,2,14,14)); metrics.setOpaque(false);
        metrics.add(metric("ФАЙЛЫ ПРОВЕРЕНО",files)); metrics.add(metric("НАХОДКИ",detections));
        metrics.add(metric("ЛОКАЛЬНЫЕ SHA-256 ИНДИКАТОРЫ",indicators));
        JPanel action=card(); action.setLayout(new BorderLayout(0,10));
        action.add(label("БЫСТРОЕ ДЕЙСТВИЕ",10,YELLOW),BorderLayout.NORTH);
        JButton scan=button("Выбрать папку и сканировать",true);
        scan.addActionListener(event->{chooseDirectory(); if(directory!=null){pageLayout.show(pages,"scanner");startScan();}});
        action.add(scan,BorderLayout.CENTER); metrics.add(action); panel.add(metrics,BorderLayout.CENTER);
        JPanel note=card(); note.setLayout(new GridLayout(2,1,0,7));
        note.add(label("СТАТУС ЗАЩИТЫ",10,YELLOW));
        note.add(label("Локальный сканер, карантин и отдельный firewall. Нативный фильтр ядра DAK пока не подключён.",12,MUTED));
        panel.add(note,BorderLayout.SOUTH); return panel;
    }

    private JPanel modulesPage() {
        JPanel panel = content();
        panel.setLayout(new BorderLayout(0, 14));
        panel.add(section("13 МОДУЛЕЙ BAV",
                "Карточки показывают фактическую готовность, а не декоративные переключатели."), BorderLayout.NORTH);

        JPanel grid = new JPanel(new GridLayout(0, 3, 12, 12));
        grid.setBackground(BLACK);
        for (int index = 0; index < MODULES.size(); index++) {
            final int moduleIndex = index;
            ModuleInfo module = MODULES.get(index);
            JPanel item = card();
            item.setLayout(new BoxLayout(item, BoxLayout.Y_AXIS));
            item.setCursor(Cursor.getPredefinedCursor(Cursor.HAND_CURSOR));
            item.setToolTipText(module.details());
            JLabel title = label(String.format(Locale.ROOT, "%02d  %s", index + 1, module.name()), 13, WHITE);
            JLabel status = label(moduleStatusText(module.status()), 10, moduleStatusColor(module.status()));
            JLabel summary = label(module.summary(), 10, MUTED);
            title.setAlignmentX(Component.LEFT_ALIGNMENT);
            status.setAlignmentX(Component.LEFT_ALIGNMENT);
            summary.setAlignmentX(Component.LEFT_ALIGNMENT);
            item.add(title);
            item.add(Box.createVerticalStrut(9));
            item.add(status);
            item.add(Box.createVerticalStrut(7));
            item.add(summary);
            item.setPreferredSize(new Dimension(250, 104));
            java.awt.event.MouseAdapter open = new java.awt.event.MouseAdapter() {
                @Override public void mouseClicked(java.awt.event.MouseEvent event) {
                    openModule(moduleIndex);
                }
            };
            item.addMouseListener(open);
            title.addMouseListener(open);
            status.addMouseListener(open);
            summary.addMouseListener(open);
            grid.add(item);
        }

        JScrollPane scroll = new JScrollPane(grid);
        scroll.setBorder(BorderFactory.createEmptyBorder());
        scroll.getViewport().setBackground(BLACK);
        scroll.setBackground(BLACK);
        panel.add(scroll, BorderLayout.CENTER);
        return panel;
    }

    private void openModule(int index) {
        if (index < 0 || index >= MODULES.size()) return;
        ModuleInfo module = MODULES.get(index);
        JDialog dialog = new JDialog(frame, "BAV · " + module.name(), true);
        dialog.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);

        JPanel root = new JPanel(new BorderLayout(0, 14));
        root.setBackground(BLACK);
        root.setBorder(BorderFactory.createEmptyBorder(18, 18, 18, 18));

        JPanel body = card();
        body.setLayout(new BorderLayout(0, 14));
        JPanel heading = new JPanel(new GridLayout(3, 1, 0, 7));
        heading.setOpaque(false);
        heading.add(label(String.format(Locale.ROOT, "MODULE %02d", index + 1), 10, YELLOW));
        heading.add(label(module.name(), 20, WHITE));
        heading.add(label(moduleStatusText(module.status()), 11, moduleStatusColor(module.status())));
        body.add(heading, BorderLayout.NORTH);

        JTextArea details = new JTextArea(module.details());
        details.setEditable(false);
        details.setLineWrap(true);
        details.setWrapStyleWord(true);
        details.setFocusable(false);
        details.setBackground(PANEL);
        details.setForeground(WHITE);
        details.setFont(new Font("Segoe UI", Font.PLAIN, 13));
        details.setBorder(BorderFactory.createEmptyBorder(4, 2, 4, 2));
        body.add(details, BorderLayout.CENTER);

        JPanel actions = new JPanel(new FlowLayout(FlowLayout.RIGHT, 8, 0));
        actions.setOpaque(false);
        JButton close = button("Закрыть", false);
        close.addActionListener(event -> dialog.dispose());
        actions.add(close);
        if (module.page() != null) {
            JButton open = button("Открыть раздел", true);
            open.addActionListener(event -> {
                dialog.dispose();
                pageLayout.show(pages, module.page());
            });
            actions.add(open);
        } else {
            JButton unavailable = button("Функция не подключена", false);
            unavailable.setEnabled(false);
            actions.add(unavailable);
        }

        root.add(body, BorderLayout.CENTER);
        root.add(actions, BorderLayout.SOUTH);
        dialog.setContentPane(root);
        dialog.setSize(680, 390);
        dialog.setMinimumSize(new Dimension(560, 330));
        dialog.setLocationRelativeTo(frame);
        dialog.setVisible(true);
    }

    private static String moduleStatusText(String status) {
        return switch (status) {
            case "AVAILABLE" -> "ДОСТУПНО · пользовательский режим";
            case "LIMITED" -> "ОГРАНИЧЕННАЯ РЕАЛИЗАЦИЯ";
            case "ADVISORY" -> "ADVISORY ONLY · БЕЗ ПРИНУЖДЕНИЯ";
            default -> "НЕ РЕАЛИЗОВАНО";
        };
    }

    private static Color moduleStatusColor(String status) {
        return switch (status) {
            case "AVAILABLE" -> new Color(105, 195, 133);
            case "LIMITED" -> YELLOW;
            case "ADVISORY" -> new Color(139, 171, 202);
            default -> new Color(196, 105, 98);
        };
    }

    private JPanel scanner() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,12));
        panel.add(section("СКАНЕР","Рекурсивная проверка без запуска исследуемых файлов"),BorderLayout.NORTH);
        JPanel top=card(); top.setLayout(new BorderLayout(10,9));
        top.add(label("ЦЕЛЕВАЯ ПАПКА",10,YELLOW),BorderLayout.NORTH); top.add(selectedPath,BorderLayout.CENTER);
        JPanel actions=new JPanel(new FlowLayout(FlowLayout.LEFT,8,0)); actions.setOpaque(false);
        JButton choose=button("Выбрать папку",false); choose.addActionListener(e->chooseDirectory()); actions.add(choose);
        JButton start=button("Начать сканирование",true); start.addActionListener(e->startScan()); actions.add(start);
        JButton stop=button("Остановить",false); stop.addActionListener(e->cancelled.set(true)); actions.add(stop);
        JButton isolate=button("Поместить выбранную находку в карантин",false); isolate.addActionListener(e->quarantineFinding()); actions.add(isolate);
        top.add(actions,BorderLayout.SOUTH); panel.add(top,BorderLayout.NORTH);
        JPanel lower=new JPanel(new BorderLayout(0,8)); lower.setOpaque(false);
        progress.setForeground(YELLOW); progress.setBackground(RAISED); lower.add(progress,BorderLayout.NORTH);
        lower.add(progressText,BorderLayout.CENTER);
        findingList.setBackground(PANEL); findingList.setForeground(WHITE);
        findingList.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        findingList.setCellRenderer(new DefaultListCellRenderer(){
            @Override public Component getListCellRendererComponent(JList<?> list,Object value,int index,boolean selected,boolean focus){
                JLabel item=(JLabel)super.getListCellRendererComponent(list,value,index,selected,focus);
                if(value instanceof ScanResult.Finding f) item.setText(f.severity()+" · "+f.name()+" · "+f.path());
                item.setBorder(BorderFactory.createEmptyBorder(8,10,8,10));
                item.setBackground(selected?new Color(58,49,0):PANEL); item.setForeground(WHITE); return item;
            }
        });
        lower.add(new JScrollPane(findingList),BorderLayout.CENTER);
        log.setEditable(false); log.setBackground(BLACK); log.setForeground(MUTED); log.setFont(new Font("Monospaced",Font.PLAIN,11));
        log.setRows(5); lower.add(new JScrollPane(log),BorderLayout.SOUTH);
        panel.add(lower,BorderLayout.CENTER); return panel;
    }

    private JPanel guard() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,14));
        panel.add(section("LIVE GUARD","Наблюдение за выбранной папкой через Java WatchService"),BorderLayout.NORTH);
        JPanel body=card(); body.setLayout(new GridLayout(5,1,0,12));
        body.add(label("Выберите каталоги, которые нужно отслеживать при создании и изменении файлов.",13,WHITE));
        body.add(liveState);
        JPanel actions=new JPanel(new FlowLayout(FlowLayout.LEFT,8,0)); actions.setOpaque(false);
        JButton choose=button("Выбрать папку",false); choose.addActionListener(e->chooseDirectory()); actions.add(choose);
        JButton start=button("Включить наблюдение",true); start.addActionListener(e->startWatcher()); actions.add(start);
        JButton stop=button("Остановить",false); stop.addActionListener(e->{watcher.close();liveState.setText("Наблюдение выключено");}); actions.add(stop);
        body.add(actions);
        body.add(label("Это не kernel minifilter и не перехватчик всех файловых операций ОС.",11,MUTED));
        body.add(label("Найденные объекты не удаляются автоматически.",11,YELLOW));
        panel.add(body,BorderLayout.NORTH); return panel;
    }

    private JPanel quarantinePage() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,12));
        panel.add(section("QUARANTINE","Хеш-проверка, безопасное восстановление, запрет перезаписи"),BorderLayout.NORTH);
        quarantineList.setBackground(PANEL); quarantineList.setForeground(WHITE);
        quarantineList.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        quarantineList.setCellRenderer(new DefaultListCellRenderer(){
            @Override public Component getListCellRendererComponent(JList<?> list,Object value,int index,boolean selected,boolean focus){
                JLabel item=(JLabel)super.getListCellRendererComponent(list,value,index,selected,focus);
                if(value instanceof QuarantineService.Entry entry)
                    item.setText(entry.name()+" · "+entry.sha256().substring(0,12)+"… · "+entry.originalPath());
                item.setBorder(BorderFactory.createEmptyBorder(9,12,9,12));
                item.setBackground(selected?new Color(58,49,0):PANEL); item.setForeground(WHITE); return item;
            }
        });
        panel.add(new JScrollPane(quarantineList),BorderLayout.CENTER);
        JPanel actions=new JPanel(new FlowLayout(FlowLayout.LEFT,8,0)); actions.setOpaque(false);
        JButton refresh=button("Обновить список",false); refresh.addActionListener(e->refreshQuarantine()); actions.add(refresh);
        JButton restore=button("Восстановить выбранное",true); restore.addActionListener(e->restoreSelected()); actions.add(restore);
        panel.add(actions,BorderLayout.SOUTH); return panel;
    }

    private JPanel defenderPage() {
        JPanel panel = content();
        panel.setLayout(new BorderLayout(0, 12));
        panel.add(section("BAV DEFENDER",
                "Единая карта модулей · каждый поток сохраняет собственный смысл и уровень доверия"),
                BorderLayout.NORTH);

        JPanel modules = new JPanel(new GridLayout(0, 2, 12, 12));
        modules.setOpaque(false);
        modules.add(defenderCard("QUICK FILE SCAN", "LOCAL · LIMITED RULESET",
                "SHA-256 local list, EICAR, conservative script heuristics and bounded one-level ZIP. No signed-vendor clean verdict."));
        modules.add(defenderCard("MULTI-ENGINE SCAN", "JAVA 21 · FAIL-CLOSED",
                "ClamAV INSTREAM + Ed25519-signed SHA-256 feed with anti-rollback; optional YARA-X. Missing required evidence means INDETERMINATE."));
        modules.add(defenderCard("ENCRYPTED QUARANTINE / AUDIT", "AES-256-GCM · HASH CHAIN",
                "Advanced engine writes an authenticated encrypted copy, keeps original intact and verifies append-only audit-chain integrity."));
        modules.add(defenderCard("LIVE GUARD", "PARTIAL · SELECTED DIRECTORIES",
                "Java WatchService monitors folders selected by the operator. It is not a system-wide filesystem filter."));
        modules.add(defenderCard("QUARANTINE / RECOVERY", "IMPLEMENTED · USER APPROVAL",
                "Reversible local quarantine, private storage, hash verification and restore collision protection. No auto-delete."));
        modules.add(defenderCard("SIGNATURE INTELLIGENCE", "PARTIAL · LOCAL UNSIGNED FEED",
                "Built-in corpus is empty. Imported SHA-256 indicators are not publisher-authenticated or auto-updated."));
        modules.add(defenderCard("HONEYPOT TELEMETRY", "OPTIONAL · DECOY EVIDENCE",
                "Go bridge stores redacted local events. A honeypot event is not proof of an infected host file and never triggers quarantine."));
        modules.add(defenderCard("BEELZEBUL · 66 RULES", "INTEGRATED · READ-ONLY",
                "Run the repository audit from the dedicated BAV tab. Findings are not endpoint malware verdicts."));
        modules.add(defenderCard("RED SPARROW CONTEXT", "IMPLEMENTED · TAGS ONLY",
                "Java 17 NFKC whole-phrase classifier on selected text. Context labels never become malware verdicts or block actions."));
        modules.add(defenderCard("HOST BEHAVIOUR / CORRELATION", "C11 · ADVISORY SIGNALS",
                "Bounded event ring, file/entropy, LOLBin and credential signals plus causal ancestry. Live kernel sensors are not active."));
        modules.add(defenderCard("DAK APPGUARD / SANDBOX", "REAPER POLICY CONTRACTS",
                "Capability subsets, trust, MAC and desktop/plugin admission. Policies are specified; privileged enforcement is not wired."));
        modules.add(defenderCard("NATIVE SECURITY GATE", "C11 · AUTHORIZATION CONTRACT",
                "Default-deny file-quarantine permission requires verified malicious evidence and user approval. No kernel broker is wired."));
        modules.add(defenderCard("SIGNED .BAV BUNDLES", "SCHEMA SPECIFIED",
                "Ed25519 bundle schema exists. Signature verification, trusted publisher store and anti-rollback activation remain unimplemented."));
        modules.add(defenderCard("SYSTEM-WIDE PREVENTION", "NOT IMPLEMENTED",
                "No kernel minifilter, process blocking, memory scan, boot scan or system-wide network enforcement is claimed."));

        JScrollPane scroll = new JScrollPane(modules);
        scroll.setBorder(BorderFactory.createEmptyBorder());
        scroll.getViewport().setBackground(BLACK);
        scroll.setBackground(BLACK);
        panel.add(scroll, BorderLayout.CENTER);
        panel.add(label("BAV показывает раздельные каналы evidence, coverage и enforcement. Недоступный или непроверенный модуль не отображается как защищающий систему.", 11, YELLOW),
                BorderLayout.SOUTH);
        return panel;
    }

    private JPanel defenderCard(String title, String maturity, String description) {
        JPanel panel = card();
        panel.setLayout(new GridLayout(3, 1, 0, 7));
        panel.add(label(title, 11, YELLOW));
        panel.add(label(maturity, 10, WHITE));
        panel.add(label("<html><div style='width:300px'>" + description + "</div></html>", 11, MUTED));
        return panel;
    }

    private JPanel multiEnginePage() {
        JPanel panel = content();
        panel.setLayout(new BorderLayout(0, 12));
        panel.add(section("MULTI-ENGINE SCAN",
                "ClamAV INSTREAM + подписанная Ed25519 SHA-256 база + опциональный YARA-X · локальные инструменты"),
                BorderLayout.NORTH);

        JPanel fields = new JPanel(new GridBagLayout());
        fields.setOpaque(false);
        GridBagConstraints constraints = new GridBagConstraints();
        constraints.insets = new Insets(4, 0, 4, 8);
        constraints.fill = GridBagConstraints.HORIZONTAL;
        constraints.weightx = 0;

        multiTargetField = new JTextField();
        hashDbField = new JTextField();
        hashSignatureField = new JTextField();
        hashPublicKeyField = new JTextField();
        yaraBinaryField = new JTextField();
        yaraRulesField = new JTextField();
        encryptedQuarantineField = new JTextField();
        quarantineKeyField = new JTextField();
        auditLogField = new JTextField();
        clamdPortField = new JTextField("3310");
        encryptedQuarantineEnabled = new JCheckBox("Создать зашифрованную копию при MALICIOUS (исходный файл не удаляется)");
        encryptedQuarantineEnabled.setOpaque(false);
        encryptedQuarantineEnabled.setForeground(WHITE);
        encryptedQuarantineEnabled.setFocusPainted(false);
        encryptedQuarantineEnabled.setFont(new Font("Segoe UI", Font.PLAIN, 11));

        int row = 0;
        addMultiPathRow(fields, constraints, row++, "Файл или папка", multiTargetField, false, "Выбрать цель");
        addMultiPathRow(fields, constraints, row++, "SHA-256 database", hashDbField, false, "DB");
        addMultiPathRow(fields, constraints, row++, "Detached Ed25519 signature", hashSignatureField, false, "SIG");
        addMultiPathRow(fields, constraints, row++, "Trusted Ed25519 public key", hashPublicKeyField, false, "KEY");
        addMultiPathRow(fields, constraints, row++, "YARA-X executable (optional)", yaraBinaryField, false, "BIN");
        addMultiPathRow(fields, constraints, row++, "YARA-X local rules (optional)", yaraRulesField, true, "RULES");
        addMultiPathRow(fields, constraints, row++, "Encrypted quarantine directory", encryptedQuarantineField, true, "DIR");
        addMultiPathRow(fields, constraints, row++, "AES-256-GCM key file", quarantineKeyField, false, "KEY");
        addMultiPathRow(fields, constraints, row++, "Hash-chain audit log (optional)", auditLogField, false, "LOG");

        constraints.gridx = 0;
        constraints.gridy = row;
        constraints.gridwidth = 1;
        constraints.weightx = 0;
        fields.add(label("ClamAV TCP port", 11, MUTED), constraints);
        constraints.gridx = 1;
        constraints.weightx = 1;
        clamdPortField.setColumns(8);
        fields.add(clamdPortField, constraints);
        JButton generateKey = button("Generate AES-256 key", false);
        generateKey.addActionListener(event -> generateAdvancedKey());
        constraints.gridx = 2;
        constraints.weightx = 0;
        fields.add(generateKey, constraints);
        row++;

        constraints.gridx = 0;
        constraints.gridy = row++;
        constraints.gridwidth = 3;
        fields.add(encryptedQuarantineEnabled, constraints);

        JPanel top = new JPanel(new BorderLayout(0, 10));
        top.setOpaque(false);
        top.add(fields, BorderLayout.CENTER);
        JPanel actions = new JPanel(new FlowLayout(FlowLayout.LEFT, 8, 0));
        actions.setOpaque(false);
        JButton run = button("Run advanced scan", true);
        run.addActionListener(event -> runMultiEngineScan());
        JButton verifyAudit = button("Verify audit chain", false);
        verifyAudit.addActionListener(event -> verifyAdvancedAudit());
        JButton restore = button("Restore encrypted item", false);
        restore.addActionListener(event -> restoreAdvancedQuarantine());
        actions.add(run);
        actions.add(verifyAudit);
        actions.add(restore);
        top.add(actions, BorderLayout.SOUTH);

        multiEngineStatus = label("INDETERMINATE until signed hash database and required ClamAV engine are available.", 11, YELLOW);
        multiEngineOutput = new JTextArea();
        multiEngineOutput.setEditable(false);
        multiEngineOutput.setLineWrap(true);
        multiEngineOutput.setWrapStyleWord(true);
        multiEngineOutput.setBackground(PANEL);
        multiEngineOutput.setForeground(WHITE);
        multiEngineOutput.setCaretColor(YELLOW);
        multiEngineOutput.setFont(new Font("Monospaced", Font.PLAIN, 11));
        multiEngineOutput.setBorder(BorderFactory.createEmptyBorder(12, 12, 12, 12));

        JPanel result = new JPanel(new BorderLayout(0, 8));
        result.setOpaque(false);
        result.add(multiEngineStatus, BorderLayout.NORTH);
        result.add(new JScrollPane(multiEngineOutput), BorderLayout.CENTER);
        JSplitPane split = new JSplitPane(JSplitPane.VERTICAL_SPLIT, top, result);
        split.setResizeWeight(0.63);
        split.setBorder(BorderFactory.createEmptyBorder());
        split.setOpaque(false);
        panel.add(split, BorderLayout.CENTER);
        panel.add(label("CLEAN возможен только при валидной подписанной базе и успешном ClamAV. Ошибка/недоступность обязательного движка = INDETERMINATE.", 10, YELLOW),
                BorderLayout.SOUTH);
        return panel;
    }

    private void addMultiPathRow(JPanel panel, GridBagConstraints constraints, int row,
                                 String title, JTextField field, boolean directory, String pickerLabel) {
        constraints.gridy = row;
        constraints.gridx = 0;
        constraints.gridwidth = 1;
        constraints.weightx = 0;
        panel.add(label(title, 11, MUTED), constraints);
        constraints.gridx = 1;
        constraints.weightx = 1;
        field.setColumns(24);
        panel.add(field, constraints);
        JButton pick = button(pickerLabel, false);
        pick.addActionListener(event -> chooseMultiPath(field, directory));
        constraints.gridx = 2;
        constraints.weightx = 0;
        panel.add(pick, constraints);
    }

    private void chooseMultiPath(JTextField field, boolean directory) {
        JFileChooser chooser = new JFileChooser();
        chooser.setFileSelectionMode(directory ? JFileChooser.DIRECTORIES_ONLY : JFileChooser.FILES_ONLY);
        if (chooser.showOpenDialog(frame) == JFileChooser.APPROVE_OPTION) {
            field.setText(chooser.getSelectedFile().toPath().toAbsolutePath().normalize().toString());
        }
    }

    private java.util.List<String> advancedCommand(String command, String... arguments) throws Exception {
        Path javaHome = Path.of(System.getProperty("java.home"));
        String javaName = System.getProperty("os.name", "").toLowerCase(Locale.ROOT).contains("win")
                ? "java.exe" : "java";
        Path javaExecutable = javaHome.resolve("bin").resolve(javaName).toAbsolutePath().normalize();
        Path application = Path.of(BeelzebubAV.class.getProtectionDomain()
                .getCodeSource().getLocation().toURI()).toAbsolutePath().normalize();
        java.util.List<String> values = new ArrayList<>();
        values.add(javaExecutable.toString());
        values.add("-cp");
        values.add(application.toString());
        values.add("dev.ivanvhs.beelzebub.Main");
        values.add(command);
        values.addAll(Arrays.asList(arguments));
        return values;
    }

    private void runAdvancedProcess(java.util.List<String> command, Duration timeout,
                                    java.util.function.Consumer<String> completion,
                                    String failurePrefix) {
        Path workingDirectory = Path.of(System.getProperty("java.io.tmpdir")).toAbsolutePath().normalize();
        new SwingWorker<dev.ivanvhs.beelzebub.engine.BoundedProcessRunner.Result, Void>() {
            @Override
            protected dev.ivanvhs.beelzebub.engine.BoundedProcessRunner.Result doInBackground()
                    throws Exception {
                return new dev.ivanvhs.beelzebub.engine.BoundedProcessRunner(2 * 1024 * 1024)
                        .run(command, workingDirectory, timeout);
            }

            @Override
            protected void done() {
                try {
                    var result = get();
                    completion.accept("exit=" + result.exitCode() + "\n" + result.stdout()
                            + (result.stderr().isBlank() ? "" : "\nSTDERR:\n" + result.stderr()));
                } catch (Exception error) {
                    completion.accept(failurePrefix + ": " + safeMessage(error));
                }
            }
        }.execute();
    }

    private void generateAdvancedKey() {
        JFileChooser chooser = new JFileChooser();
        chooser.setDialogTitle("Save owner-only AES-256-GCM quarantine key");
        chooser.setSelectedFile(new java.io.File("beelzebub-quarantine.key"));
        if (chooser.showSaveDialog(frame) != JFileChooser.APPROVE_OPTION) return;
        Path key = chooser.getSelectedFile().toPath().toAbsolutePath().normalize();
        if (Files.exists(key, LinkOption.NOFOLLOW_LINKS)) {
            JOptionPane.showMessageDialog(frame, "Файл уже существует. Перезапись запрещена.",
                    "BAV key generation", JOptionPane.WARNING_MESSAGE);
            return;
        }
        try {
            runAdvancedProcess(advancedCommand("keygen", "--output", key.toString()),
                    Duration.ofSeconds(20), output -> {
                        multiEngineOutput.setText(output);
                        if (output.startsWith("exit=0")) quarantineKeyField.setText(key.toString());
                    }, "KEYGEN FAILED");
        } catch (Exception error) {
            multiEngineOutput.setText("KEYGEN FAILED: " + error.getMessage());
        }
    }

    private void runMultiEngineScan() {
        if (multiEngineRunning) return;
        String target = multiTargetField.getText().trim();
        if (target.isEmpty()) {
            JOptionPane.showMessageDialog(frame, "Выберите файл или папку.", "BAV", JOptionPane.WARNING_MESSAGE);
            return;
        }
        String db = hashDbField.getText().trim();
        String signature = hashSignatureField.getText().trim();
        String publicKey = hashPublicKeyField.getText().trim();
        if ((db.isEmpty() || signature.isEmpty() || publicKey.isEmpty())
                && !(db.isEmpty() && signature.isEmpty() && publicKey.isEmpty())) {
            JOptionPane.showMessageDialog(frame, "DB, signature и public key указываются вместе.",
                    "BAV", JOptionPane.WARNING_MESSAGE);
            return;
        }
        String yaraBinary = yaraBinaryField.getText().trim();
        String yaraRules = yaraRulesField.getText().trim();
        if (yaraBinary.isEmpty() != yaraRules.isEmpty()) {
            JOptionPane.showMessageDialog(frame, "Для YARA-X нужны и executable, и локальные rules.",
                    "BAV", JOptionPane.WARNING_MESSAGE);
            return;
        }
        boolean encryptedQuarantine = encryptedQuarantineEnabled.isSelected();
        String quarantineDirectory = encryptedQuarantineField.getText().trim();
        String quarantineKey = quarantineKeyField.getText().trim();
        if (encryptedQuarantine && (quarantineDirectory.isEmpty() || quarantineKey.isEmpty())) {
            JOptionPane.showMessageDialog(frame, "Для encrypted quarantine выберите каталог и AES key.",
                    "BAV", JOptionPane.WARNING_MESSAGE);
            return;
        }

        final int clamPort;
        try {
            clamPort = Integer.parseInt(clamdPortField.getText().trim());
            if (clamPort < 1 || clamPort > 65535) throw new NumberFormatException();
        } catch (NumberFormatException invalid) {
            JOptionPane.showMessageDialog(frame, "ClamAV port должен быть числом 1–65535.",
                    "BAV", JOptionPane.WARNING_MESSAGE);
            return;
        }

        java.util.List<String> arguments = new ArrayList<>();
        arguments.add(target);
        if (!db.isEmpty()) {
            arguments.add("--hashdb"); arguments.add(db);
            arguments.add("--signature"); arguments.add(signature);
            arguments.add("--public-key"); arguments.add(publicKey);
        }
        arguments.add("--clam-port"); arguments.add(Integer.toString(clamPort));
        if (!yaraBinary.isEmpty()) {
            arguments.add("--yara-bin"); arguments.add(yaraBinary);
            arguments.add("--yara-rules"); arguments.add(yaraRules);
        }
        if (encryptedQuarantine) {
            arguments.add("--quarantine");
            arguments.add("--quarantine-dir"); arguments.add(quarantineDirectory);
            arguments.add("--quarantine-key"); arguments.add(quarantineKey);
        }
        String audit = auditLogField.getText().trim();
        if (!audit.isEmpty()) {
            arguments.add("--audit"); arguments.add(audit);
        }
        arguments.add("--json");

        try {
            multiEngineRunning = true;
            multiEngineStatus.setText("RUNNING · локальная multi-engine проверка");
            multiEngineOutput.setText("Running ClamAV INSTREAM + signed SHA-256 database"
                    + (yaraBinary.isEmpty() ? "" : " + YARA-X")
                    + "\nTarget: " + target);
            java.util.List<String> command = advancedCommand("scan", arguments.toArray(String[]::new));
            runAdvancedProcess(command, Duration.ofMinutes(5), output -> {
                multiEngineOutput.setText(output);
                if (output.startsWith("exit=0")) multiEngineStatus.setText("CLEAN · все обязательные engines завершились успешно");
                else if (output.startsWith("exit=2")) multiEngineStatus.setText("MALICIOUS · есть engine finding");
                else if (output.startsWith("exit=3")) multiEngineStatus.setText("INDETERMINATE · недостаточно достоверных данных");
                else multiEngineStatus.setText("ERROR · CLI invocation или runtime failure");
                multiEngineRunning = false;
            }, "SCAN FAILED");
        } catch (Exception error) {
            multiEngineRunning = false;
            multiEngineStatus.setText("INDETERMINATE · запуск не подтверждён");
            multiEngineOutput.setText("SCAN FAILED: " + error.getMessage());
        }
    }

    private void verifyAdvancedAudit() {
        String audit = auditLogField.getText().trim();
        java.util.List<String> command;
        try {
            command = audit.isEmpty()
                    ? advancedCommand("audit-verify")
                    : advancedCommand("audit-verify", "--audit", audit);
            multiEngineStatus.setText("VERIFYING · hash-chain audit");
            runAdvancedProcess(command, Duration.ofSeconds(30), output -> {
                multiEngineOutput.setText(output);
                multiEngineStatus.setText(output.startsWith("exit=0")
                        ? "AUDIT VALID · hash chain verified" : "AUDIT INVALID / INDETERMINATE");
            }, "AUDIT VERIFY FAILED");
        } catch (Exception error) {
            multiEngineStatus.setText("AUDIT INVALID / INDETERMINATE");
            multiEngineOutput.setText("AUDIT VERIFY FAILED: " + error.getMessage());
        }
    }

    private void restoreAdvancedQuarantine() {
        String id = JOptionPane.showInputDialog(frame,
                "ID зашифрованного объекта карантина:", "BAV encrypted restore",
                JOptionPane.QUESTION_MESSAGE);
        if (id == null || id.isBlank()) return;

        JFileChooser containerChooser = new JFileChooser();
        containerChooser.setDialogTitle("Выбрать AES-256-GCM quarantine container");
        if (containerChooser.showOpenDialog(frame) != JFileChooser.APPROVE_OPTION) return;
        Path container = containerChooser.getSelectedFile().toPath().toAbsolutePath().normalize();

        JFileChooser keyChooser = new JFileChooser();
        keyChooser.setDialogTitle("Выбрать owner-managed AES-256 key");
        if (!quarantineKeyField.getText().isBlank()) {
            Path suggested = Path.of(quarantineKeyField.getText().trim());
            if (Files.exists(suggested, LinkOption.NOFOLLOW_LINKS)) keyChooser.setSelectedFile(suggested.toFile());
        }
        if (keyChooser.showOpenDialog(frame) != JFileChooser.APPROVE_OPTION) return;
        Path key = keyChooser.getSelectedFile().toPath().toAbsolutePath().normalize();

        JFileChooser destinationChooser = new JFileChooser();
        destinationChooser.setDialogTitle("Выбрать путь восстановления (перезапись запрещена)");
        destinationChooser.setSelectedFile(new java.io.File(container.getFileName().toString() + ".restored"));
        if (destinationChooser.showSaveDialog(frame) != JFileChooser.APPROVE_OPTION) return;
        Path destination = destinationChooser.getSelectedFile().toPath().toAbsolutePath().normalize();
        if (Files.exists(destination, LinkOption.NOFOLLOW_LINKS)) {
            JOptionPane.showMessageDialog(frame, "Файл уже существует. Перезапись запрещена.",
                    "BAV encrypted restore", JOptionPane.WARNING_MESSAGE);
            return;
        }

        try {
            java.util.List<String> command = advancedCommand("restore",
                    "--id", id.trim(),
                    "--container", container.toString(),
                    "--destination", destination.toString(),
                    "--key", key.toString());
            multiEngineStatus.setText("RESTORING · encrypted quarantine object");
            runAdvancedProcess(command, Duration.ofMinutes(2), output -> {
                multiEngineOutput.setText(output);
                multiEngineStatus.setText(output.startsWith("exit=0")
                        ? "RESTORED · authenticated AES-GCM validation passed"
                        : "RESTORE FAILED · destination was not declared restored");
            }, "RESTORE FAILED");
        } catch (Exception error) {
            multiEngineStatus.setText("RESTORE FAILED");
            multiEngineOutput.setText("RESTORE FAILED: " + error.getMessage());
        }
    }

    private static String safeMessage(Exception error) {
        String value = error.getMessage();
        if (value == null || value.isBlank()) return error.getClass().getSimpleName();
        value = value.replaceAll("[\\r\\n\\t]", " ");
        return value.substring(0, Math.min(220, value.length()));
    }

    private JPanel repositoryAuditPage() {
        JPanel panel = content();
        panel.setLayout(new BorderLayout(0, 12));
        panel.add(section("BEELZEBUL · 66-RULE REPOSITORY AUDIT",
                "Read-only source, CI, policy and dependency assurance · отдельный результат, не malware verdict"),
                BorderLayout.NORTH);

        JPanel form = new JPanel(new GridBagLayout());
        form.setOpaque(false);
        GridBagConstraints c = new GridBagConstraints();
        c.insets = new Insets(5, 0, 5, 8);
        c.fill = GridBagConstraints.HORIZONTAL;

        repositoryRootField = new JTextField();
        pythonExecutableField = new JTextField();
        addAuditPathRow(form, c, 0, "Repository checkout", repositoryRootField, true);
        addAuditPathRow(form, c, 1, "Python 3 interpreter", pythonExecutableField, false);

        JButton run = button("Run read-only 66-rule audit", true);
        run.addActionListener(event -> runBeelzebulAudit());
        c.gridx = 0;
        c.gridy = 2;
        c.gridwidth = 3;
        form.add(run, c);

        repositoryAuditStatus = label("SELECT A CHECKOUT · BAV will not modify repository files.", 11, YELLOW);
        repositoryAuditOutput = new JTextArea();
        repositoryAuditOutput.setEditable(false);
        repositoryAuditOutput.setLineWrap(true);
        repositoryAuditOutput.setWrapStyleWord(true);
        repositoryAuditOutput.setBackground(PANEL);
        repositoryAuditOutput.setForeground(WHITE);
        repositoryAuditOutput.setFont(new Font("Monospaced", Font.PLAIN, 11));
        repositoryAuditOutput.setBorder(BorderFactory.createEmptyBorder(12, 12, 12, 12));

        JPanel results = new JPanel(new BorderLayout(0, 8));
        results.setOpaque(false);
        results.add(repositoryAuditStatus, BorderLayout.NORTH);
        results.add(new JScrollPane(repositoryAuditOutput), BorderLayout.CENTER);
        JSplitPane split = new JSplitPane(JSplitPane.VERTICAL_SPLIT, form, results);
        split.setResizeWeight(0.2);
        split.setBorder(BorderFactory.createEmptyBorder());
        split.setOpaque(false);
        panel.add(split, BorderLayout.CENTER);
        panel.add(label("Beelzebul проверяет checkout и CI. Его findings не являются обнаружением malware в произвольных пользовательских файлах.", 10, YELLOW),
                BorderLayout.SOUTH);
        return panel;
    }

    private void addAuditPathRow(JPanel panel, GridBagConstraints c, int row,
                                 String title, JTextField field, boolean directory) {
        c.gridy = row;
        c.gridx = 0;
        c.gridwidth = 1;
        c.weightx = 0;
        panel.add(label(title, 11, MUTED), c);
        c.gridx = 1;
        c.weightx = 1;
        field.setColumns(28);
        panel.add(field, c);
        JButton pick = button("Browse", false);
        pick.addActionListener(event -> {
            JFileChooser chooser = new JFileChooser();
            chooser.setFileSelectionMode(directory ? JFileChooser.DIRECTORIES_ONLY : JFileChooser.FILES_ONLY);
            if (chooser.showOpenDialog(frame) == JFileChooser.APPROVE_OPTION) {
                field.setText(chooser.getSelectedFile().toPath().toAbsolutePath().normalize().toString());
            }
        });
        c.gridx = 2;
        c.weightx = 0;
        panel.add(pick, c);
    }

    private void runBeelzebulAudit() {
        if (repositoryAuditRunning) return;
        Path root;
        Path python;
        try {
            root = Path.of(repositoryRootField.getText().trim()).toAbsolutePath().normalize();
            python = Path.of(pythonExecutableField.getText().trim()).toAbsolutePath().normalize();
            if (repositoryRootField.getText().isBlank() || pythonExecutableField.getText().isBlank()) {
                throw new java.io.IOException("Выберите checkout и Python executable.");
            }
            if (Files.isSymbolicLink(root)
                    || !Files.isDirectory(root, LinkOption.NOFOLLOW_LINKS)
                    || Files.isSymbolicLink(python)
                    || !Files.isRegularFile(python, LinkOption.NOFOLLOW_LINKS)) {
                throw new java.io.IOException("Checkout или Python executable не является обычным доверенным путём.");
            }
            Path scanner = root.resolve("tools/beelzebul.py");
            Path policy = root.resolve("security/beelzebul.v1.json");
            if (Files.isSymbolicLink(scanner) || Files.isSymbolicLink(policy)
                    || !Files.isRegularFile(scanner, LinkOption.NOFOLLOW_LINKS)
                    || !Files.isRegularFile(policy, LinkOption.NOFOLLOW_LINKS)) {
                throw new java.io.IOException("В checkout не найдены обычные tools/beelzebul.py и security/beelzebul.v1.json.");
            }
        } catch (Exception error) {
            repositoryAuditStatus.setText("AUDIT NOT STARTED");
            repositoryAuditOutput.setText("CONFIGURATION ERROR: " + safeMessage(error));
            return;
        }

        java.util.List<String> command = java.util.List.of(
                python.toString(), root.resolve("tools/beelzebul.py").toString(),
                "--root", root.toString(), "--policy",
                root.resolve("security/beelzebul.v1.json").toString(), "--json");
        repositoryAuditRunning = true;
        repositoryAuditStatus.setText("RUNNING · read-only repository assurance");
        repositoryAuditOutput.setText("Beelzebul 66-rule scan\nRepository: " + root
                + "\nMode: read-only\n");

        new SwingWorker<dev.ivanvhs.beelzebub.engine.BoundedProcessRunner.Result, Void>() {
            @Override
            protected dev.ivanvhs.beelzebub.engine.BoundedProcessRunner.Result doInBackground()
                    throws Exception {
                return new dev.ivanvhs.beelzebub.engine.BoundedProcessRunner(4 * 1024 * 1024)
                        .run(command, root, Duration.ofMinutes(3));
            }

            @Override
            protected void done() {
                repositoryAuditRunning = false;
                try {
                    var result = get();
                    repositoryAuditOutput.setText(result.stdout()
                            + (result.stderr().isBlank() ? "" : "\nSTDERR:\n" + result.stderr()));
                    if (result.stdout().contains("\"verdict\": \"blocked\"")) {
                        repositoryAuditStatus.setText("REPOSITORY POLICY BLOCK · NOT A MALWARE VERDICT");
                    } else if (result.stdout().contains("\"verdict\": \"review\"")) {
                        repositoryAuditStatus.setText("REVIEW REQUIRED · REPOSITORY ASSURANCE");
                    } else if (result.stdout().contains("\"verdict\": \"clear\"") && result.exitCode() == 0) {
                        repositoryAuditStatus.setText("NO AUTOMATED REPOSITORY FINDINGS · NOT A CERTIFICATION");
                    } else {
                        repositoryAuditStatus.setText("AUDIT INDETERMINATE · EXIT " + result.exitCode());
                    }
                } catch (Exception error) {
                    repositoryAuditStatus.setText("AUDIT INDETERMINATE");
                    repositoryAuditOutput.append("\n" + safeMessage(error));
                }
                repositoryAuditOutput.setCaretPosition(0);
            }
        }.execute();
    }

    private JPanel contextPage() {
        JPanel panel = content();
        panel.setLayout(new BorderLayout(0, 12));

        JPanel header = new JPanel(new BorderLayout(12, 0));
        header.setOpaque(false);
        header.add(section("CONTEXT REVIEW",
                "Локальные текстовые материалы · Red Sparrow taxonomy · только описательные метки"),
                BorderLayout.CENTER);
        JButton inspect = button("Проверить текстовый файл", true);
        inspect.addActionListener(event -> inspectContextFile());
        header.add(inspect, BorderLayout.EAST);
        panel.add(header, BorderLayout.NORTH);

        contextOutput = new JTextArea();
        contextOutput.setEditable(false);
        contextOutput.setLineWrap(true);
        contextOutput.setWrapStyleWord(true);
        contextOutput.setBackground(PANEL);
        contextOutput.setForeground(WHITE);
        contextOutput.setCaretColor(YELLOW);
        contextOutput.setFont(new Font("Monospaced", Font.PLAIN, 12));
        contextOutput.setBorder(BorderFactory.createEmptyBorder(14, 14, 14, 14));
        contextOutput.setText("Выберите текстовый файл для локальной контекстной классификации.\n"
                + "Файлы не отправляются по сети и не исполняются. Совпадение не означает заражение.");
        panel.add(new JScrollPane(contextOutput), BorderLayout.CENTER);
        panel.add(label("Контекстные теги не влияют на malware verdict, блокировку, карантин или capabilities.", 11, YELLOW),
                BorderLayout.SOUTH);
        return panel;
    }

    private void inspectContextFile() {
        JFileChooser chooser = new JFileChooser();
        chooser.setFileSelectionMode(JFileChooser.FILES_ONLY);
        chooser.setFileFilter(new FileNameExtensionFilter(
                "Локальные текстовые и исходные файлы", "txt", "md", "csv", "tsv",
                "json", "xml", "log", "rpr", "py", "java", "c", "h", "yaml", "yml"));
        if (chooser.showOpenDialog(frame) != JFileChooser.APPROVE_OPTION) {
            return;
        }

        Path file = chooser.getSelectedFile().toPath().toAbsolutePath().normalize();
        try {
            if (Files.isSymbolicLink(file)
                    || !Files.isRegularFile(file, LinkOption.NOFOLLOW_LINKS)) {
                throw new java.io.IOException("Разрешён только обычный локальный файл без symlink.");
            }

            java.nio.file.attribute.BasicFileAttributes before = Files.readAttributes(
                    file, java.nio.file.attribute.BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
            final int maxBytes = 4 * 1024 * 1024;
            if (before.size() > maxBytes) {
                throw new java.io.IOException("Файл превышает лимит 4 МиБ для Context Review.");
            }

            byte[] bytes;
            try (InputStream input = Files.newInputStream(file, LinkOption.NOFOLLOW_LINKS);
                 ByteArrayOutputStream output = new ByteArrayOutputStream((int) before.size())) {
                byte[] buffer = new byte[8192];
                int read;
                int total = 0;
                while ((read = input.read(buffer)) != -1) {
                    if (read > maxBytes - total) {
                        throw new java.io.IOException("Файл превысил лимит чтения Context Review.");
                    }
                    output.write(buffer, 0, read);
                    total += read;
                }
                bytes = output.toByteArray();
            }

            java.nio.file.attribute.BasicFileAttributes after = Files.readAttributes(
                    file, java.nio.file.attribute.BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
            if (!after.isRegularFile()
                    || (before.fileKey() != null && !Objects.equals(before.fileKey(), after.fileKey()))
                    || before.size() != after.size()
                    || !before.lastModifiedTime().equals(after.lastModifiedTime())) {
                throw new java.io.IOException("Файл изменился во время Context Review; результат отменён.");
            }

            String text = StandardCharsets.UTF_8.newDecoder()
                    .onMalformedInput(CodingErrorAction.REPORT)
                    .onUnmappableCharacter(CodingErrorAction.REPORT)
                    .decode(ByteBuffer.wrap(bytes))
                    .toString();
            ContextClassifier.ContextReport report = contextClassifier.classify(text);
            StringBuilder display = new StringBuilder();
            display.append("BAV CONTEXT REVIEW\n");
            display.append("Источник: ").append(file).append("\n");
            display.append("Символов: ").append(report.charactersScanned()).append("\n\n");

            if (!report.hasSensitiveContext()) {
                display.append("NO CONTEXT TAGS\n");
                display.append("Это означает только отсутствие совпадений в локальном словаре. ");
                display.append("Это не заключение о безопасности файла.\n");
            } else {
                display.append("MANUAL REVIEW TAGS · НЕ MALWARE VERDICT\n");
                for (Map.Entry<ContextClassifier.Category, java.util.List<String>> entry
                        : report.matches().entrySet()) {
                    display.append("\n[").append(entry.getKey().id()).append("]\n");
                    for (String term : entry.getValue()) {
                        display.append("  · ").append(term).append("\n");
                    }
                }
            }
            display.append("\nЛокальная обработка. Текст не исполнялся, не изменялся и не отправлялся в сеть. ");
            display.append("Контекстные метки не запускают карантин и не влияют на malware verdict.");
            contextOutput.setText(display.toString());
            contextOutput.setCaretPosition(0);
        } catch (Exception error) {
            contextOutput.setText("CONTEXT REVIEW ERROR\n" + error.getMessage()
                    + "\nРезультат не является ни clean, ни malware verdict.");
        }
    }

    private JPanel intelPage() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,12));
        panel.add(section("HONEYPOT INTELLIGENCE","События Go Beelzebub · локальная аналитика · отдельный поток от файлового сканера"),BorderLayout.NORTH);
        JPanel top=card(); top.setLayout(new BorderLayout(0,8));
        top.add(label("Данные поступают от локального BAV Event Bridge. Учитываются только нормализованные события; исходные команды, пароли, cookies, заголовки и тела запросов не сохраняются.",12,MUTED),BorderLayout.CENTER);
        JButton refresh=button("Обновить события",true); refresh.addActionListener(e->refreshIntel());
        top.add(refresh,BorderLayout.SOUTH); panel.add(top,BorderLayout.NORTH);
        intelOutput=new JTextArea(); intelOutput.setEditable(false); intelOutput.setBackground(PANEL);
        intelOutput.setForeground(WHITE); intelOutput.setCaretColor(YELLOW);
        intelOutput.setFont(new Font("Monospaced",Font.PLAIN,12));
        intelOutput.setBorder(BorderFactory.createEmptyBorder(14,14,14,14));
        panel.add(new JScrollPane(intelOutput),BorderLayout.CENTER);
        panel.add(label("Важно: honeypot-событие показывает поведение клиента на приманке, а не подтверждённое заражение файла. Такие события не запускают карантин и не меняют файлы пользователя.",11,YELLOW),BorderLayout.SOUTH);
        refreshIntel(); return panel;
    }

    private void refreshIntel() {
        if(intelOutput==null)return;
        Path root=AppPaths.events();
        StringBuilder display=new StringBuilder("BAV · HONEYPOT INTELLIGENCE\n");
        display.append("Источник: ").append(root).append("\n\n");
        if(Files.isSymbolicLink(root)) {
            display.append("Отказ: каталог событий является символической ссылкой.");
            intelOutput.setText(display.toString()); return;
        }
        if(!Files.isDirectory(root,LinkOption.NOFOLLOW_LINKS)) {
            display.append("Пока нет событий. Запустите локальный Go-мост и подключите к нему Beelzebub.\n");
            intelOutput.setText(display.toString()); return;
        }
        java.util.List<Path> logs=new ArrayList<>();
        try(var stream=Files.list(root)) {
            stream.filter(path->!Files.isSymbolicLink(path) && Files.isRegularFile(path,LinkOption.NOFOLLOW_LINKS)
                    && path.getFileName().toString().matches("events-[0-9]{4}-[0-9]{2}-[0-9]{2}-[0-9]{3}\\.ndjson"))
                    .sorted(Comparator.comparing(path->path.getFileName().toString(),Comparator.reverseOrder()))
                    .limit(8).forEach(logs::add);
        } catch(Exception error) {
            display.append("Ошибка чтения каталога событий: ").append(error.getMessage());
            intelOutput.setText(display.toString()); return;
        }
        Deque<String> rows=new ArrayDeque<>();
        int inspected=0;
        for(Path file:logs) {
            try(BufferedReader reader=Files.newBufferedReader(file,java.nio.charset.StandardCharsets.UTF_8)) {
                String line;
                while((line=reader.readLine())!=null) {
                    if(++inspected>10_000) break;
                    if(line.length()>48*1024)continue;
                    if(line.contains("\"Password\"") || line.contains("\"Cookies\"") || line.contains("\"HeadersMap\"")
                            || line.contains("\"CommandOutput\"") || line.contains("\"Body\"")) {
                        rows.addLast("REJECTED · raw/unredacted event schema in "+file.getFileName());
                    } else {
                        String severity=jsonString(line,"severity");
                        String protocol=jsonString(line,"protocol");
                        String source=jsonString(line,"source_ip");
                        String host=jsonString(line,"host");
                        String path=jsonString(line,"request_path");
                        String received=jsonString(line,"received_at");
                        String labels=jsonArray(line,"classifications");
                        rows.addLast(String.format(Locale.ROOT,"%s · %-8s %-6s %-21s %s %s %s",
                                received,severity,protocol,source,host,path,labels));
                    }
                    if(rows.size()>300)rows.removeFirst();
                }
            } catch(Exception error) {
                rows.addLast("READ ERROR · "+file.getFileName()+" · "+error.getMessage());
            }
        }
        if(rows.isEmpty())display.append("Событий пока нет.\n");
        else for(String row:rows)display.append(row).append('\n');
        display.append("\nВсего показано последних записей: ").append(rows.size());
        intelOutput.setText(display.toString()); intelOutput.setCaretPosition(0);
    }

    private static String jsonString(String json,String key) {
        String marker="\""+key+"\":";
        int start=json.indexOf(marker); if(start<0)return "-";
        start+=marker.length();
        while(start<json.length() && Character.isWhitespace(json.charAt(start)))start++;
        if(start>=json.length() || json.charAt(start)!='"')return "-";
        start++; StringBuilder value=new StringBuilder(); boolean escaped=false;
        for(int index=start;index<json.length();index++) {
            char ch=json.charAt(index);
            if(escaped){value.append(ch);escaped=false;continue;}
            if(ch=='\\'){escaped=true;continue;}
            if(ch=='"')break;
            if(ch>=0x20)value.append(ch);
        }
        return value.toString();
    }

    private static String jsonArray(String json,String key) {
        String marker="\""+key+"\":[";
        int start=json.indexOf(marker); if(start<0)return "[]";
        start+=marker.length(); int end=json.indexOf(']',start);
        if(end<0)return "[]";
        return json.substring(start,end).replace('"',' ').trim();
    }

    private JPanel signaturesPage() {
        JPanel panel=content(); panel.setLayout(new BorderLayout(0,14));
        panel.add(section("LOCAL INTELLIGENCE","Пользовательская база SHA-256 · без автообновления из сети"),BorderLayout.NORTH);
        JPanel body=card(); body.setLayout(new GridLayout(5,1,0,12));
        body.add(label("Загружено индикаторов: "+signatures.size(),18,WHITE));
        body.add(label("Формат: SHA256|HIGH|label или SHA256|CRITICAL|label",12,MUTED));
        body.add(label("Импортируйте только базы, которым доверяете. Файл списка локально валидируется.",12,WHITE));
        JButton load=button("Импортировать базу индикаторов",true); load.addActionListener(e->importSignatures()); body.add(load);
        body.add(label("Встроено: EICAR test string и ограниченные эвристики подозрительных команд.",11,YELLOW));
        panel.add(body,BorderLayout.NORTH); return panel;
    }

    private void chooseDirectory() {
        JFileChooser chooser=new JFileChooser(System.getProperty("user.home"));
        chooser.setFileSelectionMode(JFileChooser.DIRECTORIES_ONLY);
        if(chooser.showOpenDialog(frame)==JFileChooser.APPROVE_OPTION){
            directory=chooser.getSelectedFile().toPath(); selectedPath.setText(directory.toString());
        }
    }

    private void startScan() {
        if(scanning){JOptionPane.showMessageDialog(frame,"Сканирование уже выполняется.");return;}
        if(directory==null){chooseDirectory();if(directory==null)return;}
        scanning=true; cancelled.set(false); progress.setIndeterminate(true);
        progressText.setText("Сканирование запущено…"); state.setText("SCANNING · Анализ файлов");
        findingModel.clear();
        workers.submit(()->{
            try{
                ScanResult result=engine.scan(directory,cancelled,(count,bytes,current)->SwingUtilities.invokeLater(()->{
                    files.setText(Long.toString(count)); progressText.setText(count+" файлов · "+bytes+" байт · "+current.getFileName());
                }));
                SwingUtilities.invokeLater(()->{
                    scanning=false; progress.setIndeterminate(false); detections.setText(Long.toString(result.threatsFound()));
                    boolean complete=result.coverageComplete();
                    state.setText(result.threatsFound()>0?"ALERT · Нужна проверка":
                            complete?"CLEAN · Покрытие полное":"INCOMPLETE · Чистота не подтверждена");
                    progressText.setText((complete?"Покрытие полное":"Покрытие неполное")+" · "+
                            result.filesScanned()+" файлов · "+result.threatsFound()+" находок · "+
                            result.duration().toSeconds()+" сек.");
                    result.findings().forEach(f->{findingModel.addElement(f);append(f.severity()+" · "+f.name()+" · "+f.path()+" · "+f.reason());});
                    if(result.cancelled()) append("SCAN · Остановлено пользователем");
                    if(result.timedOut()) append("SCAN · Превышен лимит времени");
                    if(result.budgetExceeded()) append("SCAN · Достигнут лимит ресурсов");
                    if(result.skipped()>0) append("SCAN · Пропущено объектов: "+result.skipped());
                    if(result.failures()>0) append("SCAN · Ошибок чтения: "+result.failures());
                });
            }catch(Exception error){
                SwingUtilities.invokeLater(()->{scanning=false;progress.setIndeterminate(false);state.setText("ERROR · Проверка прервана");append(String.valueOf(error.getMessage()));});
            }
        });
    }

    private void quarantineFinding() {
        ScanResult.Finding finding=findingList.getSelectedValue(); if(finding==null)return;
        int answer=JOptionPane.showConfirmDialog(frame,
                "Переместить найденный файл в карантин?\n"+finding.path()+"\nФайл не будет удалён.",
                "Подтвердить карантин",JOptionPane.YES_NO_OPTION);
        if(answer!=JOptionPane.YES_OPTION)return;
        try{
            QuarantineService.Entry entry=quarantine.quarantine(finding.path());
            refreshQuarantine(); append("QUARANTINED · "+entry.name()+" · "+entry.sha256());
            findingModel.removeElement(finding);
        }catch(Exception error){JOptionPane.showMessageDialog(frame,error.getMessage(),"Карантин не выполнен",JOptionPane.ERROR_MESSAGE);}
    }

    private void startWatcher() {
        if(directory==null){chooseDirectory();if(directory==null)return;}
        try{watcher.start(directory);liveState.setText("Наблюдение включено: "+directory);state.setText("LIVE GUARD · Активно");}
        catch(Exception error){JOptionPane.showMessageDialog(frame,error.getMessage(),"Live Guard",JOptionPane.ERROR_MESSAGE);}
    }

    private void importSignatures() {
        JFileChooser chooser=new JFileChooser();
        chooser.setFileFilter(new FileNameExtensionFilter("SHA-256 indicator list","txt","sha256","db"));
        if(chooser.showOpenDialog(frame)!=JFileChooser.APPROVE_OPTION)return;
        try{
            int count=signatures.importFile(chooser.getSelectedFile().toPath());
            indicators.setText(Integer.toString(signatures.size()));
            JOptionPane.showMessageDialog(frame,"Импортировано индикаторов: "+count,"BAV",JOptionPane.INFORMATION_MESSAGE);
        }catch(Exception error){JOptionPane.showMessageDialog(frame,error.getMessage(),"Ошибка базы",JOptionPane.ERROR_MESSAGE);}
    }

    private void refreshQuarantine() {
        try{quarantineModel.clear();for(var entry:quarantine.list())quarantineModel.addElement(entry);}
        catch(Exception error){append("QUARANTINE ERROR · "+error.getMessage());}
    }

    private void restoreSelected() {
        QuarantineService.Entry entry=quarantineList.getSelectedValue();if(entry==null)return;
        int answer=JOptionPane.showConfirmDialog(frame,"Восстановить в исходный путь?\n"+entry.originalPath(),
                "Подтверждение восстановления",JOptionPane.YES_NO_OPTION);
        if(answer!=JOptionPane.YES_OPTION)return;
        try{Path restored=quarantine.restore(entry.id());refreshQuarantine();append("RESTORED · "+restored);}
        catch(Exception error){JOptionPane.showMessageDialog(frame,error.getMessage(),"Восстановление отменено",JOptionPane.ERROR_MESSAGE);}
    }

    private void append(String line){log.append(line+"\n");log.setCaretPosition(log.getDocument().getLength());}
    private void close(){watcher.close();workers.shutdownNow();frame.dispose();}
    private static JPanel content(){JPanel p=new JPanel();p.setBackground(BLACK);p.setBorder(BorderFactory.createEmptyBorder(24,26,24,26));return p;}
    private static JPanel card(){JPanel p=new JPanel();p.setBackground(PANEL);p.setBorder(BorderFactory.createCompoundBorder(BorderFactory.createLineBorder(BORDER),BorderFactory.createEmptyBorder(18,18,18,18)));return p;}
    private static JPanel metric(String title,JLabel value){JPanel p=card();p.setLayout(new GridLayout(2,1,0,8));p.add(label(title,10,YELLOW));p.add(value);return p;}
    private static JPanel section(String title,String subtitle){JPanel p=new JPanel(new GridLayout(2,1,0,6));p.setOpaque(false);p.add(label(title,17,YELLOW));p.add(label(subtitle,12,MUTED));return p;}
    private static JLabel label(String text,int size,Color color){JLabel l=new JLabel(text);l.setFont(new Font("Segoe UI",Font.PLAIN,size));l.setForeground(color);return l;}
    private static JButton button(String text,boolean primary){JButton b=new JButton(text);b.setFont(new Font("Segoe UI",Font.BOLD,12));b.setFocusPainted(false);b.setBorder(BorderFactory.createCompoundBorder(BorderFactory.createLineBorder(primary?YELLOW:BORDER),BorderFactory.createEmptyBorder(10,14,10,14)));b.setBackground(primary?YELLOW:RAISED);b.setForeground(primary?BLACK:WHITE);b.setOpaque(true);return b;}

    private static final class Mark extends JPanel {
        Mark(){setOpaque(false);setPreferredSize(new Dimension(62,62));}
        @Override protected void paintComponent(Graphics graphics){
            Graphics2D g=(Graphics2D)graphics.create();g.setRenderingHint(RenderingHints.KEY_ANTIALIASING,RenderingHints.VALUE_ANTIALIAS_ON);
            g.setColor(YELLOW);g.fillRoundRect(4,4,54,54,16,16);g.setColor(BLACK);g.setFont(new Font("Serif",Font.BOLD,38));g.drawString("B",17,45);
            g.setColor(BLACK);g.drawOval(42,8,8,8);g.dispose();
        }
    }
}
