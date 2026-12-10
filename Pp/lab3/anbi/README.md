# Фабрика по сборке кофеварок

Консольный Java-проект: каталог кофеварок с хранением в текстовом файле,
обменом XML/JSON, шифрованием, архивами и тестами. Лабораторная работа № 5
добавляет паттерны **Builder** и **Singleton**.

## Паттерны

### Builder (строитель)

Пакет `coffeefactory.assembly.builder`:

- `CoffeeMachineBuilder` — интерфейс со всеми этапами производства сложного
  продукта (корпус, нагреватель, насос, резервуар, заварочный блок, брендинг,
  паспорт изделия).
- `AbstractCoffeeMachineBuilder` — общая реализация этапов, хранение
  собираемого продукта и журнала замечаний.
- `EspressoMachineBuilder`, `DripMachineBuilder`, `CapsuleMachineBuilder`,
  `AutomaticMachineBuilder`, `MokaMachineBuilder`, `PodMachineBuilder` —
  конкретные линии, которые переопределяют этапы под технологию своего типа.

`CoffeeMachineDirector` задаёт правильный порядок вызова этапов, а
`AssemblyFactory` выбирает нужную линию по типу кофеварки. Продукт можно
собрать и напрямую через строителя, вызывая этапы по одному.

### Singleton (одиночка)

`coffeefactory.db.DataFileConnection` — единственное подключение к файловой
«базе данных» приложения:

- ленивая инициализация с двойной проверкой и `volatile`;
- приватный конструктор;
- `connect(...)` выполняет изначальное подключение, создаёт каталог и файл
  данных при необходимости;
- через этот же экземпляр идут чтение и запись текстового файла
  (`TextFileHandler`).

## Сборка и тесты

Windows:

```powershell
.\build.ps1        # компиляция и тесты
.\build.ps1 -Run   # тесты и запуск приложения
```

Linux/macOS:

```bash
./build.sh
```

Или Maven:

```bash
mvn test
mvn exec:java -Dexec.mainClass=coffeefactory.Main
```

Тесты: `BuilderPatternTest`, `DatabaseSingletonTest` и существующие тесты
каталога, XML/JSON, криптографии и меню (47 тестов).
