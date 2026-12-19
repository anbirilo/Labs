package coffeefactory.gui;

import coffeefactory.model.CoffeeMachine;

import javax.swing.table.AbstractTableModel;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public final class MachineTableModel extends AbstractTableModel {
    private static final String[] COLUMNS = {
            "ID",
            "Тип",
            "Модель",
            "Мощность, Вт",
            "Давление, бар",
            "Резервуар, мл",
            "Чашек",
            "Дата выпуска",
            "Цена",
            "Производитель",
            "Цвет",
            "Гарантия, мес."
    };

    private final List<CoffeeMachine> machines = new ArrayList<CoffeeMachine>();

    @Override
    public int getRowCount() {
        return machines.size();
    }

    @Override
    public int getColumnCount() {
        return COLUMNS.length;
    }

    @Override
    public String getColumnName(int column) {
        return COLUMNS[column];
    }

    @Override
    public Class<?> getColumnClass(int columnIndex) {
        switch (columnIndex) {
            case 0:
                return Long.class;
            case 3:
            case 5:
            case 6:
            case 11:
                return Integer.class;
            default:
                return String.class;
        }
    }

    @Override
    public Object getValueAt(int rowIndex, int columnIndex) {
        CoffeeMachine machine = machines.get(rowIndex);
        switch (columnIndex) {
            case 0:
                return machine.getId();
            case 1:
                return machine.getType() == null ? "" : machine.getType().getTitle();
            case 2:
                return machine.getModel();
            case 3:
                return machine.getPowerWatts();
            case 4:
                return CoffeeMachine.formatDecimal(machine.getPressureBar());
            case 5:
                return machine.getWaterTankMl();
            case 6:
                return machine.getCupsPerCycle();
            case 7:
                return CoffeeMachine.formatDate(machine.getManufactureDate());
            case 8:
                return CoffeeMachine.formatDecimal(machine.getPrice());
            case 9:
                return machine.getManufacturer();
            case 10:
                return machine.getColor();
            case 11:
                return machine.getWarrantyMonths();
            default:
                return "";
        }
    }

    public void setMachines(List<CoffeeMachine> items) {
        machines.clear();
        if (items != null) {
            machines.addAll(items);
        }
        fireTableDataChanged();
    }

    public CoffeeMachine getMachineAt(int row) {
        if (row < 0 || row >= machines.size()) {
            return null;
        }
        return machines.get(row);
    }

    public List<CoffeeMachine> getMachines() {
        return Collections.unmodifiableList(new ArrayList<CoffeeMachine>(machines));
    }
}
