package coffeefactory.assembly.builder;

import coffeefactory.model.CoffeeMachine;
import coffeefactory.model.MachineType;

import java.util.Date;
import java.util.List;

public interface CoffeeMachineBuilder {
    MachineType supportedType();

    void reset();

    void buildBody(long id, String model);

    void buildHeating(int powerWatts);

    void buildPump(double pressureBar);

    void buildWaterTank(int waterTankMl);

    void buildBrewingUnit(int cupsPerCycle);

    void buildBranding(String manufacturer, String color, int warrantyMonths);

    void buildPassport(Date manufactureDate, double price);

    CoffeeMachine getProduct();

    List<String> getNotes();
}
