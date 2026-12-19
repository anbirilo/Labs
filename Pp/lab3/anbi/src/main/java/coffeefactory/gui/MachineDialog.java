package coffeefactory.gui;

import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import coffeefactory.validation.InputValidator;

import javax.swing.BorderFactory;
import javax.swing.DefaultListCellRenderer;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JDialog;
import javax.swing.JLabel;
import javax.swing.JList;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.JTextField;
import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.FlowLayout;
import java.awt.Frame;
import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Insets;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

public final class MachineDialog extends JDialog {
    private final InputValidator validator;
    private final JTextField idField = new JTextField(12);
    private final JComboBox<MachineType> typeBox = new JComboBox<MachineType>(MachineType.values());
    private final JTextField modelField = new JTextField(20);
    private final JTextField powerField = new JTextField(12);
    private final JTextField pressureField = new JTextField(12);
    private final JTextField waterField = new JTextField(12);
    private final JTextField cupsField = new JTextField(12);
    private final JTextField dateField = new JTextField(12);
    private final JTextField priceField = new JTextField(12);
    private final JTextField manufacturerField = new JTextField(20);
    private final JTextField colorField = new JTextField(20);
    private final JTextField warrantyField = new JTextField(12);
    private final boolean idEditable;
    private CoffeeMachine result;

    public MachineDialog(Frame owner, String title, MachineForm form, InputValidator validator,
                         boolean idEditable) {
        super(owner, title, true);
        if (validator == null) {
            throw new IllegalArgumentException("Не задан валидатор");
        }
        this.validator = validator;
        this.idEditable = idEditable;
        typeBox.setRenderer(new TypeRenderer());
        setDefaultCloseOperation(DISPOSE_ON_CLOSE);
        setContentPane(buildContent());
        fill(form == null ? new MachineForm() : form);
        pack();
        setResizable(false);
        setLocationRelativeTo(owner);
    }

    public CoffeeMachine showDialog() {
        setVisible(true);
        return result;
    }

    private JComponent buildContent() {
        JPanel root = new JPanel(new BorderLayout(8, 8));
        root.setBorder(BorderFactory.createEmptyBorder(10, 10, 10, 10));

        JPanel form = new JPanel(new GridBagLayout());
        GridBagConstraints constraints = new GridBagConstraints();
        constraints.insets = new Insets(3, 3, 3, 3);
        constraints.anchor = GridBagConstraints.WEST;
        constraints.fill = GridBagConstraints.HORIZONTAL;

        int row = 0;
        addRow(form, constraints, row++, "Идентификатор", idField);
        addRow(form, constraints, row++, "Тип", typeBox);
        addRow(form, constraints, row++, "Модель", modelField);
        addRow(form, constraints, row++, "Мощность, Вт", powerField);
        addRow(form, constraints, row++, "Давление, бар", pressureField);
        addRow(form, constraints, row++, "Резервуар, мл", waterField);
        addRow(form, constraints, row++, "Чашек за цикл", cupsField);
        addRow(form, constraints, row++, "Дата выпуска", dateField);
        addRow(form, constraints, row++, "Цена", priceField);
        addRow(form, constraints, row++, "Производитель", manufacturerField);
        addRow(form, constraints, row++, "Цвет", colorField);
        addRow(form, constraints, row, "Гарантия, мес.", warrantyField);
        root.add(form, BorderLayout.CENTER);

        JPanel buttons = new JPanel(new FlowLayout(FlowLayout.RIGHT));
        JButton ok = new JButton("OK");
        JButton cancel = new JButton("Отмена");
        ok.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent event) {
                onOk();
            }
        });
        cancel.addActionListener(new ActionListener() {
            @Override
            public void actionPerformed(ActionEvent event) {
                result = null;
                dispose();
            }
        });
        buttons.add(ok);
        buttons.add(cancel);
        root.add(buttons, BorderLayout.SOUTH);
        getRootPane().setDefaultButton(ok);
        return root;
    }

    private void fill(MachineForm form) {
        idField.setText(form.getId());
        idField.setEditable(idEditable);
        typeBox.setSelectedItem(form.getType());
        modelField.setText(form.getModel());
        powerField.setText(form.getPower());
        pressureField.setText(form.getPressure());
        waterField.setText(form.getWater());
        cupsField.setText(form.getCups());
        dateField.setText(form.getDate());
        priceField.setText(form.getPrice());
        manufacturerField.setText(form.getManufacturer());
        colorField.setText(form.getColor());
        warrantyField.setText(form.getWarranty());
    }

    private MachineForm collect() {
        MachineForm form = new MachineForm();
        form.setId(idField.getText());
        form.setType((MachineType) typeBox.getSelectedItem());
        form.setModel(modelField.getText());
        form.setPower(powerField.getText());
        form.setPressure(pressureField.getText());
        form.setWater(waterField.getText());
        form.setCups(cupsField.getText());
        form.setDate(dateField.getText());
        form.setPrice(priceField.getText());
        form.setManufacturer(manufacturerField.getText());
        form.setColor(colorField.getText());
        form.setWarranty(warrantyField.getText());
        return form;
    }

    private void onOk() {
        try {
            result = collect().toMachine(validator);
            dispose();
        } catch (IllegalArgumentException exception) {
            JOptionPane.showMessageDialog(this, exception.getMessage(),
                    "Ошибка ввода", JOptionPane.WARNING_MESSAGE);
        }
    }

    private static void addRow(JPanel panel, GridBagConstraints constraints, int row,
                               String label, JComponent field) {
        constraints.gridx = 0;
        constraints.gridy = row;
        constraints.weightx = 0;
        panel.add(new JLabel(label), constraints);
        constraints.gridx = 1;
        constraints.gridy = row;
        constraints.weightx = 1;
        panel.add(field, constraints);
    }

    private static final class TypeRenderer extends DefaultListCellRenderer {
        @Override
        public Component getListCellRendererComponent(JList<?> list, Object value, int index,
                                                      boolean isSelected, boolean cellHasFocus) {
            super.getListCellRendererComponent(list, value, index, isSelected, cellHasFocus);
            if (value instanceof MachineType) {
                setText(((MachineType) value).getTitle());
            }
            return this;
        }
    }
}
