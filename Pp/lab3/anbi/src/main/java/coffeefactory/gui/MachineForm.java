package coffeefactory.gui;

import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;
import coffeefactory.validation.InputValidator;

import java.util.Date;

public final class MachineForm {
    private String id = "";
    private MachineType type;
    private String model = "";
    private String power = "";
    private String pressure = "";
    private String water = "";
    private String cups = "";
    private String date = "";
    private String price = "";
    private String manufacturer = "";
    private String color = "";
    private String warranty = "";

    public static MachineForm withDefaults() {
        MachineForm form = new MachineForm();
        form.power = "1000";
        form.pressure = "9";
        form.water = "1000";
        form.cups = "1";
        form.date = CoffeeMachine.formatDate(new Date());
        form.price = "0";
        form.warranty = "24";
        return form;
    }

    public static MachineForm of(CoffeeMachine machine) {
        MachineForm form = new MachineForm();
        if (machine == null) {
            return form;
        }
        form.id = Long.toString(machine.getId());
        form.type = machine.getType();
        form.model = safe(machine.getModel());
        form.power = Integer.toString(machine.getPowerWatts());
        form.pressure = CoffeeMachine.formatDecimal(machine.getPressureBar());
        form.water = Integer.toString(machine.getWaterTankMl());
        form.cups = Integer.toString(machine.getCupsPerCycle());
        form.date = CoffeeMachine.formatDate(machine.getManufactureDate());
        form.price = CoffeeMachine.formatDecimal(machine.getPrice());
        form.manufacturer = safe(machine.getManufacturer());
        form.color = safe(machine.getColor());
        form.warranty = Integer.toString(machine.getWarrantyMonths());
        return form;
    }

    public CoffeeMachine toMachine(InputValidator validator) {
        Long parsedId = validator.parseId(id);
        if (parsedId == null) {
            throw new IllegalArgumentException("Идентификатор должен быть целым числом больше 0");
        }
        if (type == null) {
            throw new IllegalArgumentException("Выберите тип кофеварки");
        }
        String parsedModel = validator.parseModel(model);
        if (parsedModel == null) {
            throw new IllegalArgumentException("Модель не должна быть пустой (до 80 символов, без ';')");
        }
        Integer parsedPower = validator.parsePower(power);
        if (parsedPower == null) {
            throw new IllegalArgumentException("Мощность: целое число от 0 до 5000");
        }
        Double parsedPressure = validator.parsePressure(pressure);
        if (parsedPressure == null) {
            throw new IllegalArgumentException("Давление: число от 0 до 30");
        }
        Integer parsedWater = validator.parseWater(water);
        if (parsedWater == null) {
            throw new IllegalArgumentException("Резервуар: целое число от 0 до 5000");
        }
        Integer parsedCups = validator.parseCups(cups);
        if (parsedCups == null) {
            throw new IllegalArgumentException("Чашек за цикл: целое число от 0 до 20");
        }
        Date parsedDate = null;
        if (date != null && !date.trim().isEmpty()) {
            parsedDate = validator.parseDate(date);
            if (parsedDate == null) {
                throw new IllegalArgumentException("Дата выпуска: дд.мм.гггг");
            }
        }
        Double parsedPrice = validator.parsePrice(price);
        if (parsedPrice == null) {
            throw new IllegalArgumentException("Цена: число от 0 до 10000000");
        }
        String parsedManufacturer = validator.parseLabel(manufacturer);
        if (parsedManufacturer == null) {
            throw new IllegalArgumentException("Производитель содержит недопустимые символы");
        }
        String parsedColor = validator.parseLabel(color);
        if (parsedColor == null) {
            throw new IllegalArgumentException("Цвет содержит недопустимые символы");
        }
        Integer parsedWarranty = validator.parseWarranty(warranty);
        if (parsedWarranty == null) {
            throw new IllegalArgumentException("Гарантия: целое число от 0 до 120");
        }

        CoffeeMachine machine = new CoffeeMachine();
        machine.setId(parsedId);
        machine.setType(type);
        machine.setModel(parsedModel);
        machine.setPowerWatts(parsedPower);
        machine.setPressureBar(parsedPressure);
        machine.setWaterTankMl(parsedWater);
        machine.setCupsPerCycle(parsedCups);
        machine.setManufactureDate(parsedDate);
        machine.setPrice(parsedPrice);
        machine.setManufacturer(parsedManufacturer);
        machine.setColor(parsedColor);
        machine.setWarrantyMonths(parsedWarranty);
        return machine;
    }

    public String getId() {
        return id;
    }

    public void setId(String id) {
        this.id = id;
    }

    public MachineType getType() {
        return type;
    }

    public void setType(MachineType type) {
        this.type = type;
    }

    public String getModel() {
        return model;
    }

    public void setModel(String model) {
        this.model = model;
    }

    public String getPower() {
        return power;
    }

    public void setPower(String power) {
        this.power = power;
    }

    public String getPressure() {
        return pressure;
    }

    public void setPressure(String pressure) {
        this.pressure = pressure;
    }

    public String getWater() {
        return water;
    }

    public void setWater(String water) {
        this.water = water;
    }

    public String getCups() {
        return cups;
    }

    public void setCups(String cups) {
        this.cups = cups;
    }

    public String getDate() {
        return date;
    }

    public void setDate(String date) {
        this.date = date;
    }

    public String getPrice() {
        return price;
    }

    public void setPrice(String price) {
        this.price = price;
    }

    public String getManufacturer() {
        return manufacturer;
    }

    public void setManufacturer(String manufacturer) {
        this.manufacturer = manufacturer;
    }

    public String getColor() {
        return color;
    }

    public void setColor(String color) {
        this.color = color;
    }

    public String getWarranty() {
        return warranty;
    }

    public void setWarranty(String warranty) {
        this.warranty = warranty;
    }

    private static String safe(String value) {
        return value == null ? "" : value;
    }
}
