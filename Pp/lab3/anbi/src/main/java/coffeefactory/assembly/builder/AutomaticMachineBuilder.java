package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class AutomaticMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.AUTOMATIC;
    }

    @Override
    public void buildWaterTank(int waterTankMl) {
        super.buildWaterTank(waterTankMl);
        ensureMinWaterTank(1000, "Для автоматической кофеварки");
    }
}
