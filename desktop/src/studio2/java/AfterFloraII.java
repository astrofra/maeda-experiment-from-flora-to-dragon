import java.awt.Dimension;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.GraphicsDevice;
import java.awt.RenderingHints;
import java.awt.event.ActionEvent;
import java.awt.event.MouseAdapter;
import java.awt.event.MouseEvent;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.nio.file.Path;
import javax.swing.AbstractAction;
import javax.swing.JComponent;
import javax.swing.JFrame;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;
import javax.swing.Timer;

public final class AfterFloraII {
    private static final String TITLE = "After Flora II — What the Flower Leaves Behind";
    private static final String HELP = """
        Cross a drawn line with the pointer while holding the mouse button.
        Release to pass the change to the next contour. Click on a line to make a short cut.
        A and B replay the two histories. C plays them side by side.
        M closes and rematerializes the twelfth contour from each history.
        R resets to the playable page. Space pauses. F toggles full screen.
        Esc leaves full screen or closes the window.
        """;

    public static void main(String[] args) throws Exception {
        var source = FloraInheritance.sourceFragments();
        if (args.length == 1 && args[0].equals("--verify")) {
            FloraHistories.verify(source);
            new FloraRematerialization(source).verify();
        } else if (args.length == 2 && (args[0].equals("--capture") || args[0].equals("--auditions"))) {
            FloraHistories.export(source, Path.of(args[1]), args[0].equals("--auditions"));
        } else if (args.length == 2 && args[0].equals("--rematerialize")) {
            new FloraRematerialization(source).export(Path.of(args[1]));
        } else if (args.length == 2 && args[0].equals("--fullscreen")) {
            var trial = FloraInheritance.Trial.valueOf(args[1]);
            SwingUtilities.invokeAndWait(() -> new Exhibition(source).preview(trial));
        } else if (args.length == 0) {
            SwingUtilities.invokeAndWait(() -> new Exhibition(source).open());
        } else {
            throw new IllegalArgumentException(
                "Usage: [--verify | --capture DIR | --auditions DIR | --rematerialize DIR | --fullscreen DEPOSIT|OMIT|REVERSE]");
        }
    }

    private static final class Exhibition {
        private static final long NANOS_PER_TICK = 1_000_000_000L / FloraInheritance.TICKS_PER_SECOND;
        private final FloraInheritance.Cubic[] source;
        private final FloraInheritance manual;
        private final JFrame window = new JFrame(TITLE);
        private final Canvas canvas = new Canvas();
        private final Timer timer = new Timer(16, e -> runClock());
        private FloraHistories.Replay a, b;
        private FloraRematerialization material;
        private int materialTick;
        private boolean paused;
        private long sampledAt;
        private long pending;
        private GraphicsDevice fullscreen;

        Exhibition(FloraInheritance.Cubic[] source) {
            this.source = source;
            manual = new FloraInheritance(source, FloraInheritance.Trial.REVERSE);
            window.setContentPane(canvas);
            canvas.setPreferredSize(new Dimension(960, 600));
            window.setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE);
            window.setLocationByPlatform(true);
            window.addWindowListener(new WindowAdapter() {
                @Override public void windowClosed(WindowEvent e) {
                    timer.stop();
                    if (fullscreen != null) fullscreen.setFullScreenWindow(null);
                }
            });
            MouseAdapter input = new MouseAdapter() {
                @Override public void mousePressed(MouseEvent e) {
                    if (live() && SwingUtilities.isLeftMouseButton(e) && canvas.containsImage(e)) manual.press(canvas.point(e));
                }
                @Override public void mouseDragged(MouseEvent e) { move(e); }
                @Override public void mouseMoved(MouseEvent e) { move(e); }
                @Override public void mouseExited(MouseEvent e) { if (live()) manual.leave(); }
                @Override public void mouseReleased(MouseEvent e) {
                    if (live() && SwingUtilities.isLeftMouseButton(e)) manual.release(canvas.point(e));
                }
                private void move(MouseEvent e) {
                    if (live()) {
                        if (canvas.containsImage(e) || e.getID() == MouseEvent.MOUSE_DRAGGED) manual.move(canvas.point(e));
                        else manual.leave();
                    }
                }
            };
            canvas.addMouseListener(input);
            canvas.addMouseMotionListener(input);
            bind("A", () -> replay(FloraHistories.History.A, FloraInheritance.Trial.REVERSE, false));
            bind("B", () -> replay(FloraHistories.History.B, FloraInheritance.Trial.REVERSE, false));
            bind("C", () -> replay(FloraHistories.History.A, FloraInheritance.Trial.REVERSE, true));
            bind("M", () -> {
                if (material == null) material = new FloraRematerialization(source);
                materialTick = 0;
                paused = false;
                resetClock();
            });
            bind("R", () -> {
                a = b = null;
                material = null;
                manual.reset();
                paused = false;
                resetClock();
            });
            bind("SPACE", () -> { paused = !paused; resetClock(); });
            bind("F", this::toggleFullscreen);
            bind("ESCAPE", () -> { if (fullscreen == null) window.dispose(); else toggleFullscreen(); });
            bind("F1", () -> {
                boolean wasPaused = paused;
                paused = true;
                JOptionPane.showMessageDialog(window, HELP, TITLE, JOptionPane.PLAIN_MESSAGE);
                paused = wasPaused;
                resetClock();
            });
        }

        void open() {
            window.pack();
            window.setVisible(true);
            resetClock();
            timer.start();
        }

        void preview(FloraInheritance.Trial trial) {
            replay(FloraHistories.History.A, trial, true);
            open();
            toggleFullscreen();
        }

        private void bind(String name, Runnable action) {
            canvas.getInputMap(JComponent.WHEN_IN_FOCUSED_WINDOW).put(KeyStroke.getKeyStroke(name), name);
            canvas.getActionMap().put(name, new AbstractAction() {
                @Override public void actionPerformed(ActionEvent e) { action.run(); }
            });
        }

        private void toggleFullscreen() {
            if (fullscreen == null) {
                fullscreen = window.getGraphicsConfiguration().getDevice();
                fullscreen.setFullScreenWindow(window);
            } else {
                fullscreen.setFullScreenWindow(null);
                fullscreen = null;
            }
        }

        private void replay(FloraHistories.History history, FloraInheritance.Trial trial, boolean compare) {
            material = null;
            a = new FloraHistories.Replay(source, trial, history);
            b = compare ? new FloraHistories.Replay(source, trial, FloraHistories.History.B) : null;
            paused = false;
            resetClock();
        }

        private void resetClock() {
            sampledAt = System.nanoTime();
            pending = 0;
        }

        private boolean live() { return a == null && material == null; }

        private void runClock() {
            long now = System.nanoTime();
            if (!paused) {
                // Catch up short stalls and bound work after suspension.
                pending += Math.min(now - sampledAt, 5 * NANOS_PER_TICK);
                while (pending >= NANOS_PER_TICK) {
                    pending -= NANOS_PER_TICK;
                    if (material != null) materialTick = Math.min(materialTick + 1, FloraRematerialization.LAST_TICK);
                    else if (a == null) manual.advance();
                    else if (a.work.tick() < FloraHistories.LAST_TICK) {
                        a.advance();
                        if (b != null) b.advance();
                    }
                }
            }
            sampledAt = now;
            canvas.repaint();
        }

        private final class Canvas extends JPanel {
            private int imageWidth() {
                return b == null && material == null ? FloraInheritance.WIDTH : 2 * FloraInheritance.WIDTH + 2;
            }
            private double zoom() {
                return Math.max(0.01, Math.min(getWidth() / (double) imageWidth(), getHeight() / (double) FloraInheritance.HEIGHT));
            }
            private double left() { return (getWidth() - imageWidth() * zoom()) / 2; }
            private double top() { return (getHeight() - FloraInheritance.HEIGHT * zoom()) / 2; }

            FloraInheritance.Point point(MouseEvent e) {
                return new FloraInheritance.Point((e.getX() - left()) / zoom(), (e.getY() - top()) / zoom());
            }

            boolean containsImage(MouseEvent e) {
                var p = point(e);
                return p.x() >= 0 && p.y() >= 0 && p.x() <= imageWidth() && p.y() <= FloraInheritance.HEIGHT;
            }

            @Override protected void paintComponent(Graphics graphics) {
                Graphics2D g = (Graphics2D) graphics.create();
                try {
                    g.setColor(FloraInheritance.BACKGROUND);
                    g.fillRect(0, 0, getWidth(), getHeight());
                    g.translate(left(), top());
                    g.scale(zoom(), zoom());
                    g.setRenderingHint(RenderingHints.KEY_INTERPOLATION, RenderingHints.VALUE_INTERPOLATION_BILINEAR);
                    BufferedImage first;
                    BufferedImage second;
                    if (material != null) {
                        first = material.left(materialTick);
                        second = material.right(materialTick);
                    } else {
                        first = a == null ? manual.render(false) : a.work.render(true);
                        second = b == null ? null : b.work.render(true);
                    }
                    g.drawImage(first, 0, 0, null);
                    if (second != null) {
                        g.setColor(FloraInheritance.DIVIDER);
                        g.fillRect(FloraInheritance.WIDTH, 0, 2, FloraInheritance.HEIGHT);
                        g.drawImage(second, FloraInheritance.WIDTH + 2, 0, null);
                    }
                } finally { g.dispose(); }
            }
        }
    }
}
