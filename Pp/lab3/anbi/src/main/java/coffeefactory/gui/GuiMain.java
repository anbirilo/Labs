package coffeefactory.gui;

import coffeefactory.app.AppContext;

import javax.swing.SwingUtilities;
import javax.swing.UIManager;
import java.nio.file.Paths;

public final class GuiMain {
    private GuiMain() {
    }

    public static void main(String[] args) {
        SwingUtilities.invokeLater(new Runnable() {
            @Override
            public void run() {
                try {
                    UIManager.setLookAndFeel(UIManager.getSystemLookAndFeelClassName());
                } catch (Exception ignored) {
                }
                AppContext context = AppContext.create(Paths.get("data"), false);
                context.getLogger().reset();
                context.getCatalog().loadText();
                CoffeeFactoryFrame frame = new CoffeeFactoryFrame(context);
                frame.setVisible(true);
            }
        });
    }
}
