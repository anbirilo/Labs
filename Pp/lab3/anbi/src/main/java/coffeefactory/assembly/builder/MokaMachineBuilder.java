package coffeefactory.assembly.builder;

import coffeefactory.model.MachineType;

public class MokaMachineBuilder extends AbstractCoffeeMachineBuilder {
    @Override
    public MachineType supportedType() {
        return MachineType.MOKA;
    }

    @Override
    public void buildHeating(int powerWatts) {
        super.buildHeating(powerWatts);
        forceNoHeating("Гейзерная кофеварка");
    }

    @Override
    public void buildPump(double pressureBar) {
        super.buildPump(pressureBar);
        forceNoPump("Гейзерная кофеварка");
    }
}
