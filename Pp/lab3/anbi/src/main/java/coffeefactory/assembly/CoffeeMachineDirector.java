package coffeefactory.assembly;

import coffeefactory.assembly.builder.CoffeeMachineBuilder;

/**
 * Директор сборки: знает правильный порядок этапов производства.
 * Клиент может пользоваться и строителем напрямую, но фабрика
 * собирает продукт только через директора.
 */
public final class CoffeeMachineDirector {
    public AssemblyResult construct(CoffeeMachineBuilder builder, AssemblyRequest request) {
        if (builder == null) {
            throw new IllegalArgumentException("Не выбрана линия сборки");
        }
        if (request == null || request.getType() == null) {
            throw new IllegalArgumentException("Не выбран тип кофеварки");
        }
        if (builder.supportedType() != request.getType()) {
            throw new IllegalArgumentException("Линия " + builder.supportedType()
                    + " не собирает тип " + request.getType());
        }

        builder.reset();
        builder.buildBody(request.getId(), request.getModel());
        builder.buildHeating(request.getPowerWatts());
        builder.buildPump(request.getPressureBar());
        builder.buildWaterTank(request.getWaterTankMl());
        builder.buildBrewingUnit(request.getCupsPerCycle());
        builder.buildBranding(request.getManufacturer(), request.getColor(), request.getWarrantyMonths());
        builder.buildPassport(request.getManufactureDate(), request.getPrice());
        return new AssemblyResult(builder.getProduct(), builder.getNotes());
    }
}
