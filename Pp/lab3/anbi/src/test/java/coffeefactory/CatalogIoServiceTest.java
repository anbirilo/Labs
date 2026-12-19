package coffeefactory;

import coffeefactory.gui.CatalogIoService;
import coffeefactory.json.JsonHandler;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.validation.ErrorLogger;
import coffeefactory.xml.XmlDomHandler;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

class CatalogIoServiceTest {
    @TempDir
    Path temp;

    private CatalogIoService service() {
        ErrorLogger logger = ErrorLogger.silent();
        return new CatalogIoService(new JsonHandler(logger), new XmlDomHandler(logger));
    }

    @Test
    void loadJsonRunsInOwnThreadAndReturnsMachines() throws Exception {
        Path file = temp.resolve("coffeemachines.json");
        new JsonHandler(ErrorLogger.silent()).write(file, Fixtures.pair());

        final AtomicReference<List<CoffeeMachine>> result = new AtomicReference<List<CoffeeMachine>>();
        final AtomicReference<Throwable> error = new AtomicReference<Throwable>();
        final AtomicReference<String> threadName = new AtomicReference<String>();

        Thread thread = service().loadJson(file,
                new CatalogIoService.Callback<List<CoffeeMachine>>() {
                    @Override
                    public void onSuccess(List<CoffeeMachine> value) {
                        result.set(value);
                        threadName.set(Thread.currentThread().getName());
                    }

                    @Override
                    public void onError(Throwable failure) {
                        error.set(failure);
                    }
                });
        thread.join(5000);

        assertNull(error.get());
        assertNotNull(result.get());
        assertEquals(2, result.get().size());
        assertTrue(threadName.get().startsWith("coffeefactory-json-read"));
        assertFalse(Thread.currentThread().getName().equals(threadName.get()));
    }

    @Test
    void saveJsonRunsInBackgroundThread() throws Exception {
        Path file = temp.resolve("coffeemachines.json");
        final AtomicReference<Throwable> error = new AtomicReference<Throwable>();
        final AtomicReference<String> threadName = new AtomicReference<String>();

        Thread thread = service().saveJson(file, Fixtures.pair(),
                new CatalogIoService.Callback<Void>() {
                    @Override
                    public void onSuccess(Void value) {
                        threadName.set(Thread.currentThread().getName());
                    }

                    @Override
                    public void onError(Throwable failure) {
                        error.set(failure);
                    }
                });
        thread.join(5000);

        assertNull(error.get());
        assertTrue(Files.exists(file));
        assertEquals(2, new JsonHandler(ErrorLogger.silent()).read(file).size());
        assertTrue(threadName.get().startsWith("coffeefactory-json-write"));
    }

    @Test
    void saveBothWritesJsonAndXmlInParallel() throws Exception {
        Path json = temp.resolve("coffeemachines.json");
        Path xml = temp.resolve("coffeemachines.xml");
        final AtomicReference<Throwable> error = new AtomicReference<Throwable>();
        final AtomicReference<String> threadName = new AtomicReference<String>();

        Thread thread = service().saveBoth(json, xml, Fixtures.pair(),
                new CatalogIoService.Callback<Void>() {
                    @Override
                    public void onSuccess(Void value) {
                        threadName.set(Thread.currentThread().getName());
                    }

                    @Override
                    public void onError(Throwable failure) {
                        error.set(failure);
                    }
                });
        thread.join(5000);

        assertNull(error.get());
        assertTrue(Files.exists(json));
        assertTrue(Files.exists(xml));
        assertEquals(2, new JsonHandler(ErrorLogger.silent()).read(json).size());
        assertEquals(2, new XmlDomHandler(ErrorLogger.silent()).read(xml).size());
        assertTrue(threadName.get().startsWith("coffeefactory-json+xml-write"));
    }

    @Test
    void loadBothReadsJsonAndXmlInParallel() throws Exception {
        Path json = temp.resolve("coffeemachines.json");
        Path xml = temp.resolve("coffeemachines.xml");
        new JsonHandler(ErrorLogger.silent()).write(json, Fixtures.pair());
        new XmlDomHandler(ErrorLogger.silent()).write(xml, Fixtures.pair());

        final AtomicReference<CatalogIoService.ParallelReadResult> result =
                new AtomicReference<CatalogIoService.ParallelReadResult>();
        final AtomicReference<Throwable> error = new AtomicReference<Throwable>();

        Thread thread = service().loadBoth(json, xml,
                new CatalogIoService.Callback<CatalogIoService.ParallelReadResult>() {
                    @Override
                    public void onSuccess(CatalogIoService.ParallelReadResult value) {
                        result.set(value);
                    }

                    @Override
                    public void onError(Throwable failure) {
                        error.set(failure);
                    }
                });
        thread.join(5000);

        assertNull(error.get());
        assertNotNull(result.get());
        assertEquals(2, result.get().getJson().size());
        assertEquals(2, result.get().getXml().size());
        assertEquals(result.get().getJson().get(0).getModel(), result.get().getXml().get(0).getModel());
    }

    @Test
    void missingFileIsReportedAsError() throws Exception {
        final AtomicReference<Throwable> error = new AtomicReference<Throwable>();
        final AtomicReference<String> threadName = new AtomicReference<String>();

        Thread thread = service().loadJson(temp.resolve("missing.json"),
                new CatalogIoService.Callback<List<CoffeeMachine>>() {
                    @Override
                    public void onSuccess(List<CoffeeMachine> value) {
                        throw new AssertionError("Успех не ожидался");
                    }

                    @Override
                    public void onError(Throwable failure) {
                        error.set(failure);
                        threadName.set(Thread.currentThread().getName());
                    }
                });
        thread.join(5000);

        assertNotNull(error.get());
        assertTrue(threadName.get().startsWith("coffeefactory-json-read"));
    }
}
