package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class EspressoMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.ESPRESSO;
    }

    @Override
    public void buildHeating(int powerWatts) {
        super.buildHeating(powerWatts);
        ensureMinPower(1000, "Для эспрессо");
    }

    @Override
    public void buildPump(double pressureBar) {
        super.buildPump(pressureBar);
        ensureMinPressure(9, "Для эспрессо");
    }
}
