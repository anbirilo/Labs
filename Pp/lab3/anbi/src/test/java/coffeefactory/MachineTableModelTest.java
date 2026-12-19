package coffeefactory;

import coffeefactory.gui.MachineTableModel;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import org.junit.jupiter.api.Test;

import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class MachineTableModelTest {
    @Test
    void emptyModelHasAllColumns() {
        MachineTableModel model = new MachineTableModel();
        assertEquals(0, model.getRowCount());
        assertEquals(12, model.getColumnCount());
        assertEquals("ID", model.getColumnName(0));
        assertEquals("Тип", model.getColumnName(1));
        assertEquals("Модель", model.getColumnName(2));
        assertEquals("Гарантия, мес.", model.getColumnName(11));
        assertEquals(Long.class, model.getColumnClass(0));
        assertEquals(Integer.class, model.getColumnClass(3));
        assertEquals(String.class, model.getColumnClass(2));
    }

    @Test
    void setMachinesFillsRowsAndFormatsValues() {
        MachineTableModel model = new MachineTableModel();
        model.setMachines(Fixtures.pair());

        assertEquals(2, model.getRowCount());
        assertEquals(2L, model.getValueAt(0, 0));
        assertEquals("Капельная", model.getValueAt(0, 1));
        assertEquals("Kitfort", model.getValueAt(0, 2));
        assertEquals(1300, model.getValueAt(0, 3));
        assertEquals("15", model.getValueAt(0, 4));
        assertEquals(1000, model.getValueAt(0, 5));
        assertEquals(1, model.getValueAt(0, 6));
        assertEquals("15.03.2022", model.getValueAt(0, 7));
        assertEquals("4990", model.getValueAt(0, 8));
        assertEquals("DeLonghi", model.getValueAt(0, 9));
        assertEquals("silver", model.getValueAt(0, 10));
        assertEquals(24, model.getValueAt(0, 11));
    }

    @Test
    void getMachineAtReturnsRowOrNullForBounds() {
        MachineTableModel model = new MachineTableModel();
        model.setMachines(Fixtures.pair());

        assertEquals(2L, model.getMachineAt(0).getId());
        assertEquals("Nespresso", model.getMachineAt(1).getModel());
        assertNull(model.getMachineAt(-1));
        assertNull(model.getMachineAt(2));
    }

    @Test
    void setMachinesNullClearsTableAndGetMachinesReturnsCopy() {
        MachineTableModel model = new MachineTableModel();
        List<CoffeeMachine> source = Fixtures.pair();
        model.setMachines(source);

        List<CoffeeMachine> copy = model.getMachines();
        assertEquals(2, copy.size());
        assertThrows(UnsupportedOperationException.class, copy::clear);

        source.clear();
        assertEquals(2, model.getRowCount());

        model.setMachines(null);
        assertEquals(0, model.getRowCount());
        assertTrue(model.getMachines().isEmpty());
        assertNull(model.getMachineAt(0));
    }

    @Test
    void tableShowsEmptyTypeTitleForNullType() {
        MachineTableModel model = new MachineTableModel();
        CoffeeMachine machine = Fixtures.machine(5, MachineType.MOKA, "Moka", 100);
        machine.setType(null);
        model.setMachines(java.util.Collections.singletonList(machine));
        assertEquals("", model.getValueAt(0, 1));
    }
}
