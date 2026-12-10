package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class DripMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.DRIP;
    }

    @Override
    public void buildPump(double pressureBar) {
        super.buildPump(pressureBar);
        forceNoPump("Капельная кофеварка");
    }
}
