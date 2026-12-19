package coffeefactory;

import coffeefactory.gui.MachineForm;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import coffeefactory.validation.InputValidator;
import org.junit.jupiter.api.Test;

import java.util.Date;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class MachineFormTest {
    private final InputValidator validator = new InputValidator();

    private MachineForm validForm() {
        MachineForm form = new MachineForm();
        form.setId("7");
        form.setType(MachineType.ESPRESSO);
        form.setModel("Dedica");
        form.setPower("1300");
        form.setPressure("15");
        form.setWater("1000");
        form.setCups("2");
        form.setDate("15.03.2022");
        form.setPrice("19990");
        form.setManufacturer("DeLonghi");
        form.setColor("black");
        form.setWarranty("24");
        return form;
    }

    @Test
    void validFormBuildsMachine() {
        CoffeeMachine machine = validForm().toMachine(validator);

        assertEquals(7, machine.getId());
        assertEquals(MachineType.ESPRESSO, machine.getType());
        assertEquals("Dedica", machine.getModel());
        assertEquals(1300, machine.getPowerWatts());
        assertEquals(15, machine.getPressureBar(), 0.001);
        assertEquals(1000, machine.getWaterTankMl());
        assertEquals(2, machine.getCupsPerCycle());
        assertEquals("15.03.2022", CoffeeMachine.formatDate(machine.getManufactureDate()));
        assertEquals(19990, machine.getPrice(), 0.001);
        assertEquals("DeLonghi", machine.getManufacturer());
        assertEquals("black", machine.getColor());
        assertEquals(24, machine.getWarrantyMonths());
    }

    @Test
    void ofCopiesMachineAndRoundTrips() {
        CoffeeMachine source = Fixtures.special();
        CoffeeMachine copy = MachineForm.of(source).toMachine(validator);
        assertEquals(source, copy);
    }

    @Test
    void emptyDateAndEmptyLabelsAreAllowed() {
        MachineForm form = validForm();
        form.setDate("");
        form.setManufacturer("");
        form.setColor("");

        CoffeeMachine machine = form.toMachine(validator);
        assertNull(machine.getManufactureDate());
        assertEquals("", machine.getManufacturer());
        assertEquals("", machine.getColor());
    }

    @Test
    void defaultsPlusIdModelPassValidation() {
        MachineForm form = MachineForm.withDefaults();
        form.setId("1");
        form.setType(MachineType.DRIP);
        form.setModel("Kitfort");

        CoffeeMachine machine = form.toMachine(validator);
        assertNotNull(machine.getManufactureDate());
        assertEquals(1000, machine.getPowerWatts());
        assertEquals(9, machine.getPressureBar(), 0.001);
        assertEquals(1000, machine.getWaterTankMl());
        assertEquals(1, machine.getCupsPerCycle());
        assertEquals(24, machine.getWarrantyMonths());
        assertEquals("", machine.getManufacturer());
    }

    @Test
    void invalidFieldsAreRejectedWithMessages() {
        assertMessage("Идентификатор", modify(form -> form.setId("0")));
        assertMessage("Идентификатор", modify(form -> form.setId("abc")));
        assertMessage("тип", modify(form -> form.setType(null)));
        assertMessage("Модель", modify(form -> form.setModel("  ")));
        assertMessage("Модель", modify(form -> form.setModel("bad;model")));
        assertMessage("Мощность", modify(form -> form.setPower("-1")));
        assertMessage("Мощность", modify(form -> form.setPower("6000")));
        assertMessage("Давление", modify(form -> form.setPressure("31")));
        assertMessage("Резервуар", modify(form -> form.setWater("abc")));
        assertMessage("Чашек", modify(form -> form.setCups("21")));
        assertMessage("Дата", modify(form -> form.setDate("31.02.2022")));
        assertMessage("Цена", modify(form -> form.setPrice("-5")));
        assertMessage("Производитель", modify(form -> form.setManufacturer("bad@name")));
        assertMessage("Цвет", modify(form -> form.setColor("red!")));
        assertMessage("Гарантия", modify(form -> form.setWarranty("121")));
    }

    @Test
    void formattedDecimalValuesRoundTrip() {
        MachineForm form = validForm();
        form.setPressure("9.5");
        form.setPrice("10.5");

        CoffeeMachine machine = form.toMachine(validator);
        MachineForm again = MachineForm.of(machine);
        assertEquals("9.50", again.getPressure());
        assertEquals("10.50", again.getPrice());
        assertTrue(new Date(0).before(machine.getManufactureDate()));
    }

    private MachineForm modify(FormMutator mutator) {
        MachineForm form = validForm();
        mutator.apply(form);
        return form;
    }

    private void assertMessage(String fragment, MachineForm form) {
        IllegalArgumentException exception = assertThrows(IllegalArgumentException.class,
                () -> form.toMachine(validator));
        assertTrue(exception.getMessage().contains(fragment),
                "Ожидали фрагмент «" + fragment + "» в сообщении: " + exception.getMessage());
    }

    private interface FormMutator {
        void apply(MachineForm form);
    }
}
