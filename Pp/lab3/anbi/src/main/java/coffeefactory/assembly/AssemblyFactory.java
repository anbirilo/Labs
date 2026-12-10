package coffeefactory.assembly;

import coffeefactory.assembly.builder.AutomaticMachineBuilder;
import coffeefactory.assembly.builder.CapsuleMachineBuilder;
import coffeefactory.assembly.builder.CoffeeMachineBuilder;
import coffeefactory.assembly.builder.DripMachineBuilder;
import coffeefactory.assembly.builder.EspressoMachineBuilder;
import coffeefactory.assembly.builder.MokaMachineBuilder;
import coffeefactory.assembly.builder.PodMachineBuilder;
import coffeefactory.model.MachineType;

import java.util.Arrays;
import java.util.List;

/**
 * Фабрика выбирает подходящую линию-строителя и передаёт её директору.
 */
public final class AssemblyFactory {
    private final CoffeeMachineDirector director;
    private final List<CoffeeMachineBuilder> lines;

    public AssemblyFactory() {
        this(new CoffeeMachineDirector());
    }

    public AssemblyFactory(CoffeeMachineDirector director) {
        if (director == null) {
            throw new IllegalArgumentException("Не назначен директор сборки");
        }
        this.director = director;
        this.lines = Arrays.asList(
                new EspressoMachineBuilder(),
                new DripMachineBuilder(),
                new CapsuleMachineBuilder(),
                new AutomaticMachineBuilder(),
                new MokaMachineBuilder(),
                new PodMachineBuilder()
        );
    }

    public AssemblyResult assemble(AssemblyRequest request) {
        if (request == null || request.getType() == null) {
            throw new IllegalArgumentException("Не выбран тип кофеварки");
        }
        for (CoffeeMachineBuilder line : lines) {
            if (line.supportedType() == request.getType()) {
                return director.construct(line, request);
            }
        }
        throw new IllegalArgumentException("Нет линии сборки для типа " + request.getType());
    }

    public MachineType[] availableTypes() {
        MachineType[] types = new MachineType[lines.size()];
        for (int i = 0; i < lines.size(); i++) {
            types[i] = lines.get(i).supportedType();
        }
        return types;
    }
}
