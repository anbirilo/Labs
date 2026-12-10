package coffeefactory;

import coffeefactory.assembly.AssemblyRequest;
import coffeefactory.assembly.AssemblyResult;
import coffeefactory.assembly.CoffeeMachineDirector;
import coffeefactory.assembly.builder.AbstractCoffeeMachineBuilder;
import coffeefactory.assembly.builder.CoffeeMachineBuilder;
import coffeefactory.assembly.builder.EspressoMachineBuilder;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import coffeefactory.validation.InputValidator;
import org.junit.jupiter.api.Test;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class BuilderPatternTest {
    private final InputValidator validator = new InputValidator();

    @Test
    void builderAllowsStepByStepProductionWithoutDirector() {
        EspressoMachineBuilder builder = new EspressoMachineBuilder();
        builder.reset();
        builder.buildBody(5, "Dedica");
        builder.buildHeating(800);
        builder.buildPump(5);
        builder.buildWaterTank(900);
        builder.buildBrewingUnit(2);
        builder.buildBranding("DeLonghi", "silver", 24);
        builder.buildPassport(validator.parseDate("15.03.2022"), 24990);

        CoffeeMachine machine = builder.getProduct();
        assertEquals(5, machine.getId());
        assertEquals(MachineType.ESPRESSO, machine.getType());
        assertEquals("Dedica", machine.getModel());
        assertEquals(1000, machine.getPowerWatts());
        assertEquals(9, machine.getPressureBar(), 0.001);
        assertEquals(24, machine.getWarrantyMonths());
        assertEquals("DeLonghi", machine.getManufacturer());
        assertEquals("15.03.2022", CoffeeMachine.formatDate(machine.getManufactureDate()));
        assertEquals(2, builder.getNotes().size());
        assertTrue(builder.getNotes().get(0).contains("мощность"));
        assertTrue(builder.getNotes().get(1).contains("давление"));
    }

    @Test
    void builderCannotReturnProductBeforeReset() {
        CoffeeMachineBuilder builder = new EspressoMachineBuilder();
        assertThrows(IllegalStateException.class, builder::getProduct);
        assertThrows(IllegalStateException.class, () -> builder.buildHeating(1000));
        assertThrows(IllegalStateException.class, () -> builder.buildBody(1, "Model"));
    }

    @Test
    void resetClearsProductAndNotes() {
        EspressoMachineBuilder builder = new EspressoMachineBuilder();
        builder.reset();
        builder.buildBody(1, "First");
        builder.buildHeating(100);
        CoffeeMachine first = builder.getProduct();
        assertFalse(builder.getNotes().isEmpty());

        builder.reset();
        assertTrue(builder.getNotes().isEmpty());
        builder.buildBody(2, "Second");
        CoffeeMachine second = builder.getProduct();

        assertNotSame(first, second);
        assertEquals("First", first.getModel());
        assertEquals("Second", second.getModel());
        assertEquals(1, first.getId());
        assertEquals(2, second.getId());
    }

    @Test
    void builderRejectsInvalidFieldValues() {
        EspressoMachineBuilder builder = new EspressoMachineBuilder();
        builder.reset();
        assertThrows(IllegalArgumentException.class, () -> builder.buildBody(0, "Model"));
        assertThrows(IllegalArgumentException.class, () -> builder.buildBody(1, "  "));
        assertThrows(IllegalArgumentException.class, () -> builder.buildHeating(-1));
        assertThrows(IllegalArgumentException.class, () -> builder.buildPump(-1));
        assertThrows(IllegalArgumentException.class, () -> builder.buildWaterTank(-1));
        assertThrows(IllegalArgumentException.class, () -> builder.buildBrewingUnit(-1));
        assertThrows(IllegalArgumentException.class, () -> builder.buildBranding("", "", -1));
        assertThrows(IllegalArgumentException.class, () -> builder.buildPassport(null, -1));
    }

    @Test
    void directorCallsEveryProductionStageInOrder() {
        RecordingBuilder builder = new RecordingBuilder();
        AssemblyResult result = new CoffeeMachineDirector().construct(builder, request());

        assertEquals(Arrays.asList(
                "reset",
                "body:10",
                "heating:1200",
                "pump:15.0",
                "water:800",
                "brewing:2",
                "branding:Factory",
                "passport:19990.0"
        ), builder.calls);
        assertEquals(10, result.getMachine().getId());
        assertEquals("Director Model", result.getMachine().getModel());
    }

    @Test
    void directorRejectsNullAndForeignLine() {
        CoffeeMachineDirector director = new CoffeeMachineDirector();
        assertThrows(IllegalArgumentException.class, () -> director.construct(null, request()));
        assertThrows(IllegalArgumentException.class, () -> director.construct(new EspressoMachineBuilder(), null));
        AssemblyRequest drip = request();
        drip.setType(MachineType.DRIP);
        assertThrows(IllegalArgumentException.class,
                () -> director.construct(new EspressoMachineBuilder(), drip));
    }

    private AssemblyRequest request() {
        AssemblyRequest request = new AssemblyRequest();
        request.setId(10);
        request.setType(MachineType.ESPRESSO);
        request.setModel("Director Model");
        request.setPowerWatts(1200);
        request.setPressureBar(15);
        request.setWaterTankMl(800);
        request.setCupsPerCycle(2);
        request.setManufactureDate(new Date(0));
        request.setPrice(19990);
        request.setManufacturer("Factory");
        request.setColor("black");
        request.setWarrantyMonths(24);
        return request;
    }

    private static final class RecordingBuilder extends AbstractCoffeeMachineBuilder {
        private final List<String> calls = new ArrayList<String>();

        @Override
        public MachineType supportedType() {
            return MachineType.ESPRESSO;
        }

        @Override
        public void reset() {
            super.reset();
            calls.add("reset");
        }

        @Override
        public void buildBody(long id, String model) {
            super.buildBody(id, model);
            calls.add("body:" + id);
        }

        @Override
        public void buildHeating(int powerWatts) {
            super.buildHeating(powerWatts);
            calls.add("heating:" + powerWatts);
        }

        @Override
        public void buildPump(double pressureBar) {
            super.buildPump(pressureBar);
            calls.add("pump:" + pressureBar);
        }

        @Override
        public void buildWaterTank(int waterTankMl) {
            super.buildWaterTank(waterTankMl);
            calls.add("water:" + waterTankMl);
        }

        @Override
        public void buildBrewingUnit(int cupsPerCycle) {
            super.buildBrewingUnit(cupsPerCycle);
            calls.add("brewing:" + cupsPerCycle);
        }

        @Override
        public void buildBranding(String manufacturer, String color, int warrantyMonths) {
            super.buildBranding(manufacturer, color, warrantyMonths);
            calls.add("branding:" + manufacturer);
        }

        @Override
        public void buildPassport(Date manufactureDate, double price) {
            super.buildPassport(manufactureDate, price);
            calls.add("passport:" + price);
        }
    }
}
