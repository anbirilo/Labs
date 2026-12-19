package coffeefactory.gui;

import coffeefactory.json.JsonHandler;
import coffeefactory.model.CoffeeMachine;
import coffeefactory.xml.XmlDomHandler;

import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

public final class CatalogIoService {
    public interface Callback<T> {
        void onSuccess(T value);

        void onError(Throwable error);
    }

    public static final class ParallelReadResult {
        private final List<CoffeeMachine> json;
        private final List<CoffeeMachine> xml;

        ParallelReadResult(List<CoffeeMachine> json, List<CoffeeMachine> xml) {
            this.json = json;
            this.xml = xml;
        }

        public List<CoffeeMachine> getJson() {
            return json;
        }

        public List<CoffeeMachine> getXml() {
            return xml;
        }
    }

    private final JsonHandler jsonHandler;
    private final XmlDomHandler xmlHandler;

    public CatalogIoService(JsonHandler jsonHandler, XmlDomHandler xmlHandler) {
        if (jsonHandler == null || xmlHandler == null) {
            throw new IllegalArgumentException("Не заданы обработчики JSON/XML");
        }
        this.jsonHandler = jsonHandler;
        this.xmlHandler = xmlHandler;
    }

    public Thread loadJson(final Path path, final Callback<List<CoffeeMachine>> callback) {
        return start("json-read", new Runnable() {
            @Override
            public void run() {
                try {
                    callback.onSuccess(jsonHandler.read(path));
                } catch (Throwable error) {
                    callback.onError(error);
                }
            }
        });
    }

    public Thread saveJson(final Path path, final List<CoffeeMachine> machines,
                           final Callback<Void> callback) {
        return start("json-write", new Runnable() {
            @Override
            public void run() {
                try {
                    jsonHandler.write(path, machines);
                    callback.onSuccess(null);
                } catch (Throwable error) {
                    callback.onError(error);
                }
            }
        });
    }

    public Thread loadXml(final Path path, final Callback<List<CoffeeMachine>> callback) {
        return start("xml-read", new Runnable() {
            @Override
            public void run() {
                try {
                    callback.onSuccess(xmlHandler.read(path));
                } catch (Throwable error) {
                    callback.onError(error);
                }
            }
        });
    }

    public Thread saveXml(final Path path, final List<CoffeeMachine> machines,
                          final Callback<Void> callback) {
        return start("xml-write", new Runnable() {
            @Override
            public void run() {
                try {
                    xmlHandler.write(path, machines);
                    callback.onSuccess(null);
                } catch (Throwable error) {
                    callback.onError(error);
                }
            }
        });
    }

    public Thread loadBoth(final Path jsonPath, final Path xmlPath,
                           final Callback<ParallelReadResult> callback) {
        return start("json+xml-read", new Runnable() {
            @Override
            public void run() {
                final AtomicReference<List<CoffeeMachine>> json = new AtomicReference<List<CoffeeMachine>>();
                final AtomicReference<List<CoffeeMachine>> xml = new AtomicReference<List<CoffeeMachine>>();
                final AtomicReference<Throwable> error = new AtomicReference<Throwable>();

                Thread jsonThread = new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            json.set(jsonHandler.read(jsonPath));
                        } catch (Throwable failure) {
                            error.compareAndSet(null, failure);
                        }
                    }
                }, "coffeefactory-json-read-parallel");

                Thread xmlThread = new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            xml.set(xmlHandler.read(xmlPath));
                        } catch (Throwable failure) {
                            error.compareAndSet(null, failure);
                        }
                    }
                }, "coffeefactory-xml-read-parallel");

                jsonThread.start();
                xmlThread.start();
                join(jsonThread);
                join(xmlThread);

                Throwable failure = error.get();
                if (failure != null) {
                    callback.onError(failure);
                } else {
                    callback.onSuccess(new ParallelReadResult(json.get(), xml.get()));
                }
            }
        });
    }

    public Thread saveBoth(final Path jsonPath, final Path xmlPath, final List<CoffeeMachine> machines,
                           final Callback<Void> callback) {
        return start("json+xml-write", new Runnable() {
            @Override
            public void run() {
                final AtomicReference<Throwable> error = new AtomicReference<Throwable>();

                Thread jsonThread = new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            jsonHandler.write(jsonPath, machines);
                        } catch (Throwable failure) {
                            error.compareAndSet(null, failure);
                        }
                    }
                }, "coffeefactory-json-write-parallel");

                Thread xmlThread = new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            xmlHandler.write(xmlPath, machines);
                        } catch (Throwable failure) {
                            error.compareAndSet(null, failure);
                        }
                    }
                }, "coffeefactory-xml-write-parallel");

                jsonThread.start();
                xmlThread.start();
                join(jsonThread);
                join(xmlThread);

                Throwable failure = error.get();
                if (failure != null) {
                    callback.onError(failure);
                } else {
                    callback.onSuccess(null);
                }
            }
        });
    }

    private static Thread start(String suffix, Runnable task) {
        Thread thread = new Thread(task, "coffeefactory-" + suffix);
        thread.setDaemon(true);
        thread.start();
        return thread;
    }

    private static void join(Thread thread) {
        try {
            thread.join();
        } catch (InterruptedException exception) {
            Thread.currentThread().interrupt();
        }
    }
}
