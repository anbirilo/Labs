package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class CapsuleMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.CAPSULE;
    }

    @Override
    public void buildBrewingUnit(int cupsPerCycle) {
        super.buildBrewingUnit(cupsPerCycle);
        forceSingleCup("Капсульная кофеварка");
    }
}
