package coffeefactory;

import coffeefactory.app.AppContext;
import coffeefactory.gui.CoffeeFactoryFrame;
import coffeefactory.model.MachineType;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import javax.swing.SwingUtilities;
import java.awt.GraphicsEnvironment;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;

import static org.junit.jupiter.api.Assertions.assertNotNull;

class CoffeeFactoryFrameTest {
    @TempDir
    Path temp;

    @Test
    void frameIsCreatedOnEdtWithLoadedCatalog() throws Exception {
        Assumptions.assumeFalse(GraphicsEnvironment.isHeadless(), "Нет графической среды");

        AppContext context = AppContext.create(temp, false);
        context.getCatalog().add(Fixtures.machine(1, MachineType.DRIP, "Kitfort", 4990));

        final AtomicReference<CoffeeFactoryFrame> frame = new AtomicReference<CoffeeFactoryFrame>();
        SwingUtilities.invokeAndWait(new Runnable() {
            @Override
            public void run() {
                frame.set(new CoffeeFactoryFrame(context));
            }
        });
        try {
            assertNotNull(frame.get());
        } finally {
            SwingUtilities.invokeAndWait(new Runnable() {
                @Override
                public void run() {
                    frame.get().dispose();
                }
            });
        }
    }
}
