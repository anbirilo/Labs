package coffeefactory;

import coffeefactory.db.DataFileConnection;
import coffeefactory.io.TextFileHandler;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.validation.ErrorLogger;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.lang.reflect.Constructor;
import java.lang.reflect.Modifier;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class DatabaseSingletonTest {
    @TempDir
    Path temp;

    @Test
    void getInstanceAlwaysReturnsSameObject() {
        DataFileConnection first = DataFileConnection.getInstance();
        DataFileConnection second = DataFileConnection.getInstance();
        assertSame(first, second);
    }

    @Test
    void constructorIsPrivate() throws Exception {
        Constructor<DataFileConnection> constructor = DataFileConnection.class.getDeclaredConstructor();
        assertTrue(Modifier.isPrivate(constructor.getModifiers()));
        assertThrows(IllegalAccessException.class, constructor::newInstance);
    }

    @Test
    void connectCreatesDatabaseFileAndRemembersIt() {
        DataFileConnection database = DataFileConnection.getInstance();
        Path nested = temp.resolve("nested").resolve("coffeemachines.txt");
        Path connected = database.connect(nested);

        assertTrue(database.isConnected());
        assertTrue(Files.exists(connected));
        assertTrue(Files.isDirectory(nested.getParent()));
        assertEquals(nested.toAbsolutePath().normalize(), connected);
        assertEquals(connected, database.connectedFile());
    }

    @Test
    void readAndWriteGoThroughSingleton() {
        DataFileConnection database = DataFileConnection.getInstance();
        Path file = database.connect(temp.resolve("singleton.txt"));

        database.writeAllLines(file, Arrays.asList("first", "second"));
        List<String> lines = database.readAllLines(file);
        assertEquals(2, lines.size());
        assertEquals("first", lines.get(0));
        assertEquals("second", lines.get(1));

        database.writeString(file, "id;type\n1;ESPRESSO\n");
        assertEquals(Arrays.asList("id;type", "1;ESPRESSO"), database.readAllLines(file));
    }

    @Test
    void connectRejectsNullFile() {
        assertThrows(IllegalArgumentException.class, () -> DataFileConnection.getInstance().connect(null));
    }

    @Test
    void textFileHandlerUsesInjectedDatabaseConnection() {
        DataFileConnection database = DataFileConnection.getInstance();
        Path file = database.connect(temp.resolve("machines.txt"));
        ErrorLogger logger = new ErrorLogger(temp.resolve("errors.log"), false);
        TextFileHandler handler = new TextFileHandler(logger, database);

        List<CoffeeMachine> source = Fixtures.pair();
        handler.write(file, source);
        assertEquals(source, handler.read(file));
        assertEquals(source.get(0).toFileLine(), database.readAllLines(file).get(1));
    }
}
