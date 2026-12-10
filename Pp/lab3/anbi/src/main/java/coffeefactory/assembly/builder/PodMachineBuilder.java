package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class PodMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.POD;
    }

    @Override
    public void buildBrewingUnit(int cupsPerCycle) {
        super.buildBrewingUnit(cupsPerCycle);
        forceSingleCup("Чалдовая кофеварка");
    }
}
