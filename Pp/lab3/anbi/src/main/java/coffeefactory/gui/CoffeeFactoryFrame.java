package coffeefactory.gui;

import coffeefactory.app.AppContext;
import coffeefactory.app.DataPaths;
import coffeefactory.assembly.AssemblyFactory;
import coffeefactory.assembly.AssemblyRequest;
import coffeefactory.assembly.AssemblyResult;
import coffeefactory.catalog.MachineCatalog;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import coffeefactory.sort.MachineComparators;
import coffeefactory.validation.InputValidator;

import javax.swing.BorderFactory;
import javax.swing.DefaultListModel;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.JList;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.JScrollPane;
import javax.swing.JSplitPane;
import javax.swing.JTable;
import javax.swing.JTextArea;
import javax.swing.ListSelectionModel;
import javax.swing.SwingUtilities;
import javax.swing.WindowConstants;
import javax.swing.event.ListSelectionEvent;
import javax.swing.event.ListSelectionListener;
import java.awt.BorderLayout;
import java.awt.Dimension;
import java.awt.FlowLayout;
import java.awt.Font;
import java.awt.GridLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.Date;
import java.util.List;

public final class CoffeeFactoryFrame extends JFrame {
    private final MachineCatalog catalog;
    private final InputValidator validator;
    private final AssemblyFactory assemblyFactory;
    private final DataPaths paths;
    private final CatalogIoService ioService;

    private final MachineTableModel tableModel = new MachineTableModel();
    private final JTable table = new JTable(tableModel);
    private final DefaultListModel<String> listModel = new DefaultListModel<String>();
    private final JList<String> list = new JList<String>(listModel);
    private final JTextArea logArea = new JTextArea(8, 32);
    private final JLabel status = new JLabel("Готово");
    private final JComboBox<String> sortBox = new JComboBox<String>(new String[]{
            "По id", "По цене", "По мощности", "По модели", "По производителю", "По дате"
    });
    private final List<JButton> ioButtons = new ArrayList<JButton>();
    private boolean syncingSelection;

    public CoffeeFactoryFrame(AppContext context) {
        super("Фабрика кофеварок — Swing и потоки (лабораторная 6)");
        if (context == null) {
            throw new IllegalArgumentException("Не задан контекст приложения");
        }
        this.catalog = context.getCatalog();
        this.validator = context.getValidator();
        this.assemblyFactory = context.getAssemblyFactory();
        this.paths = context.getPaths();
        this.ioService = new CatalogIoService(context.getJsonHandler(), context.getDomHandler());

        setDefaultCloseOperation(WindowConstants.EXIT_ON_CLOSE);
        setLayout(new BorderLayout(8, 8));
        add(buildToolbar(), BorderLayout.NORTH);
        add(buildCenter(), BorderLayout.CENTER);
        add(buildStatusBar(), BorderLayout.SOUTH);
        wireSelectionSync();
        refreshTable();
        setSize(1180, 720);
        setMinimumSize(new Dimension(900, 560));
        setLocationRelativeTo(null);
    }

    private JComponent buildToolbar() {
        JPanel toolbar = new JPanel(new FlowLayout(FlowLayout.LEFT, 6, 6));
        toolbar.setBorder(BorderFactory.createTitledBorder("Операции"));

        toolbar.add(button("Добавить (Builder)", new Runnable() {
            @Override
            public void run() {
                addMachine();
            }
        }));
        toolbar.add(button("Редактировать", new Runnable() {
            @Override
            public void run() {
                editMachine();
            }
        }));
        toolbar.add(button("Удалить", new Runnable() {
            @Override
            public void run() {
                deleteMachine();
            }
        }));
        toolbar.add(new JLabel("Сортировка:"));
        toolbar.add(sortBox);
        toolbar.add(button("Применить", new Runnable() {
            @Override
            public void run() {
                sortMachines();
            }
        }));
        toolbar.add(new JLabel("|"));

        toolbar.add(ioButton("Читать JSON", new Runnable() {
            @Override
            public void run() {
                startRead("JSON", true);
            }
        }));
        toolbar.add(ioButton("Записать JSON", new Runnable() {
            @Override
            public void run() {
                startWrite("JSON", true);
            }
        }));
        toolbar.add(ioButton("Читать XML", new Runnable() {
            @Override
            public void run() {
                startRead("XML", false);
            }
        }));
        toolbar.add(ioButton("Записать XML", new Runnable() {
            @Override
            public void run() {
                startWrite("XML", false);
            }
        }));
        toolbar.add(ioButton("Читать JSON+XML", new Runnable() {
            @Override
            public void run() {
                readBoth();
            }
        }));
        toolbar.add(ioButton("Записать JSON+XML", new Runnable() {
            @Override
            public void run() {
                writeBoth();
            }
        }));
        return toolbar;
    }

    private JComponent buildCenter() {
        table.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        table.setRowHeight(22);
        table.setFillsViewportHeight(true);
        table.getTableHeader().setReorderingAllowed(false);

        JScrollPane tableScroll = new JScrollPane(table);
        tableScroll.setBorder(BorderFactory.createTitledBorder("Каталог кофеварок (таблица)"));

        list.setSelectionMode(ListSelectionModel.SINGLE_SELECTION);
        list.setFont(new Font(Font.MONOSPACED, Font.PLAIN, 12));
        JScrollPane listScroll = new JScrollPane(list);
        listScroll.setBorder(BorderFactory.createTitledBorder("Список моделей"));

        logArea.setEditable(false);
        logArea.setFont(new Font(Font.MONOSPACED, Font.PLAIN, 12));
        JScrollPane logScroll = new JScrollPane(logArea);
        logScroll.setBorder(BorderFactory.createTitledBorder("Журнал операций (потоки)"));

        JPanel right = new JPanel(new GridLayout(2, 1, 8, 8));
        right.add(listScroll);
        right.add(logScroll);

        JSplitPane split = new JSplitPane(JSplitPane.HORIZONTAL_SPLIT, tableScroll, right);
        split.setResizeWeight(0.72);
        split.setBorder(null);
        return split;
    }

    private JComponent buildStatusBar() {
        JPanel panel = new JPanel(new BorderLayout());
        panel.setBorder(BorderFactory.createEmptyBorder(0, 8, 4, 8));
        panel.add(status, BorderLayout.WEST);
        return panel;
    }

    private JButton button(String text, final Runnable action) {
        JButton button = new JButton(text);
        button.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent event) {
                action.run();
            }
        });
        return button;
    }

    private JButton ioButton(String text, Runnable action) {
        JButton button = button(text, action);
        ioButtons.add(button);
        return button;
    }

    private void wireSelectionSync() {
        table.getSelectionModel().addListSelectionListener(new ListSelectionListener() {
            @Override
            public void valueChanged(ListSelectionEvent event) {
                if (event.getValueIsAdjusting() || syncingSelection) {
                    return;
                }
                int row = table.getSelectedRow();
                if (row < 0 || row >= listModel.size()) {
                    return;
                }
                syncingSelection = true;
                try {
                    list.setSelectedIndex(row);
                    list.ensureIndexIsVisible(row);
                } finally {
                    syncingSelection = false;
                }
            }
        });
        list.addListSelectionListener(new ListSelectionListener() {
            @Override
            public void valueChanged(ListSelectionEvent event) {
                if (event.getValueIsAdjusting() || syncingSelection) {
                    return;
                }
                int index = list.getSelectedIndex();
                if (index < 0 || index >= table.getRowCount()) {
                    return;
                }
                syncingSelection = true;
                try {
                    table.setRowSelectionInterval(index, index);
                    table.scrollRectToVisible(table.getCellRect(index, 0, true));
                } finally {
                    syncingSelection = false;
                }
            }
        });
    }

    private void refreshTable() {
        List<CoffeeMachine> machines = catalog.getListStorage().getAll();
        tableModel.setMachines(machines);
        listModel.clear();
        for (CoffeeMachine machine : machines) {
            String type = machine.getType() == null ? "?" : machine.getType().getTitle();
            listModel.addElement(machine.getId() + " — " + machine.getModel() + " (" + type + ")");
        }
        status.setText("Записей: " + machines.size());
    }

    private void addMachine() {
        MachineForm form = MachineForm.withDefaults();
        form.setId(Long.toString(nextId()));
        form.setType(MachineType.ESPRESSO);
        MachineDialog dialog = new MachineDialog(this, "Новая кофеварка (сборка Builder)",
                form, validator, true);
        CoffeeMachine draft = dialog.showDialog();
        if (draft == null) {
            return;
        }
        try {
            AssemblyResult result = assemblyFactory.assemble(toRequest(draft));
            for (String note : result.getNotes()) {
                log(note);
            }
            if (catalog.add(result.getMachine())) {
                log("Собрано через Builder: id=" + result.getMachine().getId()
                        + ", модель " + result.getMachine().getModel());
                refreshTable();
            } else {
                showError("Запись с id=" + draft.getId() + " уже существует");
            }
        } catch (RuntimeException exception) {
            showError("Не удалось собрать кофеварку: " + message(exception));
        }
    }

    private void editMachine() {
        CoffeeMachine selected = selectedMachine();
        if (selected == null) {
            showInfo("Выберите кофеварку в таблице или списке");
            return;
        }
        MachineDialog dialog = new MachineDialog(this, "Редактирование id=" + selected.getId(),
                MachineForm.of(selected), validator, false);
        CoffeeMachine updated = dialog.showDialog();
        if (updated == null) {
            return;
        }
        if (catalog.update(updated)) {
            log("Обновлена запись id=" + updated.getId() + ", модель " + updated.getModel());
            refreshTable();
        } else {
            showError("Не удалось обновить запись id=" + updated.getId());
        }
    }

    private void deleteMachine() {
        CoffeeMachine selected = selectedMachine();
        if (selected == null) {
            showInfo("Выберите кофеварку в таблице или списке");
            return;
        }
        int answer = JOptionPane.showConfirmDialog(this,
                "Удалить «" + selected.getModel() + "» (id=" + selected.getId() + ")?",
                "Подтверждение удаления", JOptionPane.YES_NO_OPTION, JOptionPane.QUESTION_MESSAGE);
        if (answer != JOptionPane.YES_OPTION) {
            return;
        }
        if (catalog.remove(selected.getId())) {
            log("Удалена запись id=" + selected.getId());
            refreshTable();
        } else {
            showError("Не удалось удалить запись id=" + selected.getId());
        }
    }

    private void sortMachines() {
        catalog.sort(selectedComparator());
        refreshTable();
        log("Сортировка: " + sortBox.getSelectedItem());
    }

    private Comparator<CoffeeMachine> selectedComparator() {
        switch (sortBox.getSelectedIndex()) {
            case 1:
                return MachineComparators.BY_PRICE;
            case 2:
                return MachineComparators.BY_POWER;
            case 3:
                return MachineComparators.BY_MODEL;
            case 4:
                return MachineComparators.BY_MANUFACTURER;
            case 5:
                return MachineComparators.BY_DATE;
            default:
                return MachineComparators.BY_ID;
        }
    }

    private void startRead(final String label, final boolean json) {
        setBusy(true);
        CatalogIoService.Callback<List<CoffeeMachine>> callback =
                new CatalogIoService.Callback<List<CoffeeMachine>>() {
                    @Override
                    public void onSuccess(final List<CoffeeMachine> machines) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                catalog.replaceAll(machines, true);
                                refreshTable();
                                log(label + " прочитан в потоке " + threadName
                                        + ": " + machines.size() + " записей");
                                setBusy(false);
                            }
                        });
                    }

                    @Override
                    public void onError(final Throwable error) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                log("Ошибка чтения " + label + " в потоке " + threadName
                                        + ": " + message(error));
                                showError("Не удалось прочитать " + label + ": " + message(error));
                                setBusy(false);
                            }
                        });
                    }
                };
        if (json) {
            ioService.loadJson(paths.json(), callback);
        } else {
            ioService.loadXml(paths.xml(), callback);
        }
    }

    private void startWrite(final String label, final boolean json) {
        final List<CoffeeMachine> snapshot = catalog.getListStorage().getAll();
        setBusy(true);
        CatalogIoService.Callback<Void> callback = new CatalogIoService.Callback<Void>() {
            @Override
            public void onSuccess(Void value) {
                final String threadName = Thread.currentThread().getName();
                SwingUtilities.invokeLater(new Runnable() {
                    @Override
                    public void run() {
                        log(label + " записан в потоке " + threadName
                                + ": " + snapshot.size() + " записей");
                        setBusy(false);
                    }
                });
            }

            @Override
            public void onError(final Throwable error) {
                final String threadName = Thread.currentThread().getName();
                SwingUtilities.invokeLater(new Runnable() {
                    @Override
                    public void run() {
                        log("Ошибка записи " + label + " в потоке " + threadName
                                + ": " + message(error));
                        showError("Не удалось записать " + label + ": " + message(error));
                        setBusy(false);
                    }
                });
            }
        };
        if (json) {
            ioService.saveJson(paths.json(), snapshot, callback);
        } else {
            ioService.saveXml(paths.xml(), snapshot, callback);
        }
    }

    private void readBoth() {
        setBusy(true);
        ioService.loadBoth(paths.json(), paths.xml(),
                new CatalogIoService.Callback<CatalogIoService.ParallelReadResult>() {
                    @Override
                    public void onSuccess(final CatalogIoService.ParallelReadResult value) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                catalog.replaceAll(value.getJson(), true);
                                refreshTable();
                                log("Параллельное чтение (" + threadName + "): JSON="
                                        + value.getJson().size() + ", XML=" + value.getXml().size());
                                JOptionPane.showMessageDialog(CoffeeFactoryFrame.this,
                                        "JSON: " + value.getJson().size() + " записей\n"
                                                + "XML: " + value.getXml().size() + " записей",
                                        "Параллельное чтение JSON и XML",
                                        JOptionPane.INFORMATION_MESSAGE);
                                setBusy(false);
                            }
                        });
                    }

                    @Override
                    public void onError(final Throwable error) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                log("Ошибка параллельного чтения в потоке " + threadName
                                        + ": " + message(error));
                                showError("Не удалось прочитать JSON+XML: " + message(error));
                                setBusy(false);
                            }
                        });
                    }
                });
    }

    private void writeBoth() {
        final List<CoffeeMachine> snapshot = catalog.getListStorage().getAll();
        setBusy(true);
        ioService.saveBoth(paths.json(), paths.xml(), snapshot,
                new CatalogIoService.Callback<Void>() {
                    @Override
                    public void onSuccess(Void value) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                log("Параллельная запись (" + threadName + "): JSON и XML, "
                                        + snapshot.size() + " записей");
                                setBusy(false);
                            }
                        });
                    }

                    @Override
                    public void onError(final Throwable error) {
                        final String threadName = Thread.currentThread().getName();
                        SwingUtilities.invokeLater(new Runnable() {
                            @Override
                            public void run() {
                                log("Ошибка параллельной записи в потоке " + threadName
                                        + ": " + message(error));
                                showError("Не удалось записать JSON+XML: " + message(error));
                                setBusy(false);
                            }
                        });
                    }
                });
    }

    private void setBusy(boolean busy) {
        for (JButton button : ioButtons) {
            button.setEnabled(!busy);
        }
        if (busy) {
            status.setText("Идёт обмен с файлами...");
        }
    }

    private CoffeeMachine selectedMachine() {
        return tableModel.getMachineAt(table.getSelectedRow());
    }

    private long nextId() {
        long max = 0;
        for (CoffeeMachine machine : catalog.getListStorage().getAll()) {
            if (machine.getId() > max) {
                max = machine.getId();
            }
        }
        return max + 1;
    }

    private static AssemblyRequest toRequest(CoffeeMachine machine) {
        AssemblyRequest request = new AssemblyRequest();
        request.setId(machine.getId());
        request.setType(machine.getType());
        request.setModel(machine.getModel());
        request.setPowerWatts(machine.getPowerWatts());
        request.setPressureBar(machine.getPressureBar());
        request.setWaterTankMl(machine.getWaterTankMl());
        request.setCupsPerCycle(machine.getCupsPerCycle());
        request.setManufactureDate(machine.getManufactureDate());
        request.setPrice(machine.getPrice());
        request.setManufacturer(machine.getManufacturer());
        request.setColor(machine.getColor());
        request.setWarrantyMonths(machine.getWarrantyMonths());
        return request;
    }

    private void log(String message) {
        String time = new SimpleDateFormat("HH:mm:ss").format(new Date());
        logArea.append("[" + time + "] " + message + System.lineSeparator());
        logArea.setCaretPosition(logArea.getDocument().getLength());
    }

    private void showError(String message) {
        JOptionPane.showMessageDialog(this, message, "Ошибка", JOptionPane.ERROR_MESSAGE);
    }

    private void showInfo(String message) {
        JOptionPane.showMessageDialog(this, message, "Подсказка", JOptionPane.INFORMATION_MESSAGE);
    }

    private static String message(Throwable error) {
        if (error == null) {
            return "неизвестная ошибка";
        }
        String text = error.getMessage();
        return text == null || text.isEmpty() ? error.getClass().getSimpleName() : text;
    }
}
