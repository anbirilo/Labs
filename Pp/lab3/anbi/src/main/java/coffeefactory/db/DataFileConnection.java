package coffeefactory.db;

import coffeefactory.common.DataAccessException;
import coffeefactory.common.Io;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

/**
 * Singleton: единственное подключение к файловой "базе данных" приложения.
 * Экземпляр создаётся лениво и хранит путь к основному файлу данных,
 * а также предоставляет общие операции чтения/записи.
 */
public final class DataFileConnection {
    private static final Path DEFAULT_DATABASE = java.nio.file.Paths.get("data", "coffeemachines.txt");

    private static volatile DataFileConnection instance;

    private Path connectedFile;

    private DataFileConnection() {
    }

    public static DataFileConnection getInstance() {
        DataFileConnection local = instance;
        if (local == null) {
            synchronized (DataFileConnection.class) {
                local = instance;
                if (local == null) {
                    local = new DataFileConnection();
                    instance = local;
                }
            }
        }
        return local;
    }

    /**
     * Изначальное подключение к базе данных (файлу данных).
     * При необходимости создаёт каталог и пустой файл.
     */
    public synchronized Path connect() {
        return connect(DEFAULT_DATABASE);
    }

    public synchronized Path connect(Path file) {
        if (file == null) {
            throw new IllegalArgumentException("Не указан файл базы данных");
        }
        Path normalized = file.toAbsolutePath().normalize();
        Io.ensureParent(normalized);
        try {
            if (!Files.exists(normalized)) {
                Files.createFile(normalized);
            }
        } catch (IOException exception) {
            throw new DataAccessException("Не удалось подключиться к " + normalized, exception);
        }
        connectedFile = normalized;
        return connectedFile;
    }

    public synchronized boolean isConnected() {
        return connectedFile != null;
    }

    public synchronized Path connectedFile() {
        if (connectedFile == null) {
            throw new IllegalStateException("Нет подключения к базе данных");
        }
        return connectedFile;
    }

    public boolean exists(Path file) {
        return file != null && Files.exists(file);
    }

    public List<String> readAllLines(Path file) {
        if (file == null) {
            throw new IllegalArgumentException("Не указан файл базы данных");
        }
        try {
            return Files.readAllLines(file, StandardCharsets.UTF_8);
        } catch (IOException exception) {
            throw new DataAccessException("Не удалось прочитать " + file, exception);
        }
    }

    public void writeString(Path file, String content) {
        if (file == null) {
            throw new IllegalArgumentException("Не указан файл базы данных");
        }
        Io.writeString(file, content == null ? "" : content);
    }

    public void writeAllLines(Path file, List<String> lines) {
        if (lines == null) {
            throw new IllegalArgumentException("Нет строк для записи");
        }
        StringBuilder builder = new StringBuilder();
        for (String line : lines) {
            builder.append(line == null ? "" : line).append('\n');
        }
        writeString(file, builder.toString());
    }
}
