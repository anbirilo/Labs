package coffeefactory.assembly.builder;

import coffeefactory.model.CoffeeMachine;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Date;
import java.util.List;

/**
 * Общая часть строителей: хранит собираемый продукт и журнал замечаний.
 * Этапы объявлены в интерфейсе и реализованы здесь, а конкретные линии
 * переопределяют только те этапы, где нужна своя технология.
 */
public abstract class AbstractCoffeeMachineBuilder implements CoffeeMachineBuilder {
    private CoffeeMachine product;
    private final List<String> notes = new ArrayList<String>();

    @Override
    public void reset() {
        product = new CoffeeMachine();
        product.setType(supportedType());
        notes.clear();
    }

    @Override
    public void buildBody(long id, String model) {
        CoffeeMachine machine = product();
        if (id <= 0) {
            throw new IllegalArgumentException("Не указан идентификатор");
        }
        if (model == null || model.trim().isEmpty()) {
            throw new IllegalArgumentException("Не указана модель");
        }
        machine.setId(id);
        machine.setModel(model.trim());
    }

    @Override
    public void buildHeating(int powerWatts) {
        if (powerWatts < 0) {
            throw new IllegalArgumentException("Мощность не может быть отрицательной");
        }
        product().setPowerWatts(powerWatts);
    }

    @Override
    public void buildPump(double pressureBar) {
        if (pressureBar < 0 || Double.isNaN(pressureBar) || Double.isInfinite(pressureBar)) {
            throw new IllegalArgumentException("Давление должно быть неотрицательным числом");
        }
        product().setPressureBar(pressureBar);
    }

    @Override
    public void buildWaterTank(int waterTankMl) {
        if (waterTankMl < 0) {
            throw new IllegalArgumentException("Объём резервуара не может быть отрицательным");
        }
        product().setWaterTankMl(waterTankMl);
    }

    @Override
    public void buildBrewingUnit(int cupsPerCycle) {
        if (cupsPerCycle < 0) {
            throw new IllegalArgumentException("Число чашек не может быть отрицательным");
        }
        product().setCupsPerCycle(cupsPerCycle);
    }

    @Override
    public void buildBranding(String manufacturer, String color, int warrantyMonths) {
        if (warrantyMonths < 0) {
            throw new IllegalArgumentException("Гарантия не может быть отрицательной");
        }
        CoffeeMachine machine = product();
        machine.setManufacturer(manufacturer == null ? "" : manufacturer);
        machine.setColor(color == null ? "" : color);
        machine.setWarrantyMonths(warrantyMonths);
    }

    @Override
    public void buildPassport(Date manufactureDate, double price) {
        if (price < 0 || Double.isNaN(price) || Double.isInfinite(price)) {
            throw new IllegalArgumentException("Цена должна быть неотрицательным числом");
        }
        CoffeeMachine machine = product();
        machine.setManufactureDate(manufactureDate);
        machine.setPrice(price);
    }

    @Override
    public final CoffeeMachine getProduct() {
        return product();
    }

    @Override
    public final List<String> getNotes() {
        return Collections.unmodifiableList(notes);
    }

    protected final CoffeeMachine product() {
        if (product == null) {
            throw new IllegalStateException("Сборка не начата: вызовите reset()");
        }
        return product;
    }

    protected final void note(String message) {
        notes.add(message);
    }

    protected final void ensureMinPower(int minPowerWatts, String reason) {
        CoffeeMachine machine = product();
        if (machine.getPowerWatts() < minPowerWatts) {
            machine.setPowerWatts(minPowerWatts);
            note(reason + " мощность поднята до " + minPowerWatts + " Вт");
        }
    }

    protected final void ensureMinPressure(double minPressureBar, String reason) {
        CoffeeMachine machine = product();
        if (machine.getPressureBar() < minPressureBar) {
            machine.setPressureBar(minPressureBar);
            note(reason + " давление поднято до " + CoffeeMachine.formatDecimal(minPressureBar) + " бар");
        }
    }

    protected final void ensureMinWaterTank(int minWaterTankMl, String reason) {
        CoffeeMachine machine = product();
        if (machine.getWaterTankMl() < minWaterTankMl) {
            machine.setWaterTankMl(minWaterTankMl);
            note(reason + " объём резервуара увеличен до " + minWaterTankMl + " мл");
        }
    }

    protected final void forceSingleCup(String reason) {
        CoffeeMachine machine = product();
        if (machine.getCupsPerCycle() != 1) {
            machine.setCupsPerCycle(1);
            note(reason + " рассчитана на 1 чашку за цикл");
        }
    }

    protected final void forceNoHeating(String reason) {
        CoffeeMachine machine = product();
        if (machine.getPowerWatts() != 0) {
            machine.setPowerWatts(0);
            note(reason + " работает без электронагрева");
        }
    }

    protected final void forceNoPump(String reason) {
        CoffeeMachine machine = product();
        if (Double.compare(machine.getPressureBar(), 0) != 0) {
            machine.setPressureBar(0);
            note(reason + " работает без насоса высокого давления");
        }
    }
}
