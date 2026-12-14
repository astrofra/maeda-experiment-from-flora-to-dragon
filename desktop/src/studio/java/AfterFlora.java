import java.awt.CardLayout;
import java.awt.Dimension;
import java.awt.Graphics;
import java.awt.event.ActionEvent;
import java.awt.event.MouseAdapter;
import java.awt.event.MouseEvent;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Locale;
import javax.imageio.ImageIO;
import javax.swing.AbstractAction;
import javax.swing.JComponent;
import javax.swing.JFrame;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.KeyStroke;
import javax.swing.SwingUtilities;
import javax.swing.Timer;

public final class AfterFlora {
    private static final String TITLE = "After Flora — The Unwritten Petal";
    private static final AfterFloraModel.Study[] SEQUENCE = AfterFloraModel.Study.values();
    private static final String HELP = """
        Click to advance. Drag horizontally or use ← and → to scrub.
        Space plays or pauses. S toggles 1/8 speed.
        P switches between the flower and a single petal.
        J jumps to the fold or to the midpoint of the shape change.
        R opens the live restored calendar and returns to your place.
        0 opens the original 2 → 3 transition. Esc closes the window.
        """;

    public static void main(String[] args) throws Exception {
        if (args.length == 0) {
            SwingUtilities.invokeAndWait(() -> {
                try { new Exhibition().open(); }
                catch (IOException e) { throw new java.io.UncheckedIOException(e); }
            });
        } else if (args.length == 1 && args[0].equals("--verify")) {
            AfterFloraCheck.run(new AfterFloraModel());
        } else if (args.length == 5 && args[0].equals("--render")) {
            write(new AfterFloraModel(), args[1], args[2], args[3], Path.of(args[4]));
        } else if (args.length == 3 && args[0].equals("--batch")) {
            batch(Path.of(args[1]), Path.of(args[2]));
        } else {
            throw new IllegalArgumentException("Usage: [--verify | --render STUDY PHASE VIEW PNG | --batch MANIFEST OUTPUT]");
        }
    }

    private static void write(AfterFloraModel model, String study, String phase, String view, Path path)
        throws IOException {
        BufferedImage frame = model.render(AfterFloraModel.Study.parse(study), Double.parseDouble(phase),
            AfterFloraModel.View.valueOf(view.toUpperCase(Locale.ROOT)));
        ImageIO.write(frame, "png", path.toFile());
    }

    private static void batch(Path manifest, Path output) throws IOException {
        Files.createDirectories(output);
        AfterFloraModel model = new AfterFloraModel();
        try (var rows = Files.lines(manifest)) {
            var iterator = rows.iterator();
            while (iterator.hasNext()) {
                String row = iterator.next();
                if (row.isBlank() || row.startsWith("#")) continue;
                String[] fields = row.split("\\s+");
                if (fields.length != 4 || !fields[0].matches("[a-zA-Z0-9_-]+\\.png")) {
                    throw new IllegalArgumentException("Expected NAME.png STUDY PHASE VIEW: " + row);
                }
                write(model, fields[1], fields[2], fields[3], output.resolve(fields[0]));
            }
        }
    }

    private static final class Exhibition {
        private final AfterFloraModel model = new AfterFloraModel();
        private final cal2panel liveReference = FloraReference.panel();
        private final JFrame window = new JFrame(TITLE);
        private final CardLayout layout = new CardLayout();
        private final JPanel cards = new JPanel(layout);
        private final JPanel canvas = new JPanel() {
            @Override protected void paintComponent(Graphics g) {
                super.paintComponent(g);
                if (frame != null) g.drawImage(frame, 0, 0, null);
            }
        };
        private final Timer timer = new Timer(16, event -> tick());
        private BufferedImage frame;
        private int index;
        private double phase;
        private boolean playing, slow, live;
        private long lastTick;
        private AfterFloraModel.View view = AfterFloraModel.View.FLOWER;

        Exhibition() throws IOException {
            canvas.setPreferredSize(new Dimension(AfterFloraModel.SIZE, AfterFloraModel.SIZE));
            cards.add(canvas, "studio");
            cards.add(liveReference, "live");
            window.setContentPane(cards);
            window.setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE);
            window.setResizable(false);
            window.setLocationByPlatform(true);
            window.addWindowListener(new java.awt.event.WindowAdapter() {
                @Override public void windowClosed(java.awt.event.WindowEvent e) { timer.stop(); }
            });
            MouseAdapter mouse = new MouseAdapter() {
                private int start;
                private boolean dragging;

                @Override public void mousePressed(MouseEvent e) {
                    start = e.getX();
                    dragging = false;
                }

                @Override public void mouseDragged(MouseEvent e) {
                    if (Math.abs(e.getX() - start) >= 3) dragging = true;
                    if (dragging) scrub((double) e.getX() / (canvas.getWidth() - 1));
                }

                @Override public void mouseReleased(MouseEvent e) {
                    if (dragging) scrub((double) e.getX() / (canvas.getWidth() - 1));
                    else select((index + 1) % SEQUENCE.length, true);
                }
            };
            canvas.addMouseListener(mouse);
            canvas.addMouseMotionListener(mouse);
            bind("SPACE", () -> {
                if (!live) {
                    if (phase == 1) phase = 0;
                    playing = !playing;
                    lastTick = System.nanoTime();
                    present();
                }
            });
            bind("S", () -> { slow = !slow; if (!live) present(); });
            bind("LEFT", () -> scrub(phase - 1.0 / 120));
            bind("RIGHT", () -> scrub(phase + 1.0 / 120));
            bind("shift LEFT", () -> scrub(phase - 1.0 / 2000));
            bind("shift RIGHT", () -> scrub(phase + 1.0 / 2000));
            bind("P", () -> {
                if (!live) {
                    AfterFloraModel.View alternate = SEQUENCE[index] == AfterFloraModel.Study.SEAM
                        ? AfterFloraModel.View.DETAIL : AfterFloraModel.View.PETAL;
                    view = view == AfterFloraModel.View.FLOWER ? alternate : AfterFloraModel.View.FLOWER;
                    present();
                }
            });
            bind("J", () -> scrub(switch (SEQUENCE[index]) {
                case OVERRUN -> AfterFloraModel.overrunPhase(model.contact);
                case SEAM -> 0.5;
                case RELAY -> AfterFloraModel.relayPhase(model.contact);
                default -> AfterFloraModel.SILENCE_PHASE;
            }));
            bind("R", this::toggleReference);
            bind("0", () -> { if (live) toggleReference(); select(0, false); });
            bind("F1", () -> {
                playing = false;
                JOptionPane.showMessageDialog(window, HELP, TITLE, JOptionPane.PLAIN_MESSAGE);
                if (!live) present();
            });
            bind("ESCAPE", window::dispose);
        }

        private void bind(String stroke, Runnable handler) {
            cards.getInputMap(JComponent.WHEN_IN_FOCUSED_WINDOW).put(KeyStroke.getKeyStroke(stroke), stroke);
            cards.getActionMap().put(stroke, new AbstractAction() {
                @Override public void actionPerformed(ActionEvent e) { handler.run(); }
            });
        }

        void open() {
            present();
            window.pack();
            window.setVisible(true);
            timer.start();
        }

        private AfterFloraModel.View defaultView() {
            return SEQUENCE[index] == AfterFloraModel.Study.SEAM
                ? AfterFloraModel.View.DETAIL : AfterFloraModel.View.FLOWER;
        }

        private void select(int next, boolean play) {
            index = next;
            phase = 0;
            view = defaultView();
            playing = play;
            lastTick = System.nanoTime();
            present();
        }

        private void toggleReference() {
            live = !live;
            playing = false;
            timer.setDelay(live ? 5 : 16);
            layout.show(cards, live ? "live" : "studio");
            if (live) {
                window.setTitle("Flora Calendar · live Java reference · R to return");
                tick();
            } else present();
        }

        private void scrub(double position) {
            if (live) return;
            playing = false;
            phase = Math.max(0, Math.min(1, position));
            present();
        }

        private void tick() {
            if (live) {
                FloraClock.fixedDate = null;
                FloraClock.tick();
                liveReference.renderFrame();
                liveReference.repaint();
            } else if (playing) {
                long now = System.nanoTime();
                double speed = slow ? 0.125 : 1;
                phase = Math.min(1, phase + speed * (now - lastTick) / 1e6 / SEQUENCE[index].milliseconds);
                lastTick = now;
                if (phase == 1) playing = false;
                present();
            }
        }

        private void present() {
            AfterFloraModel.Study study = SEQUENCE[index];
            frame = model.render(study, phase, view);
            double progress = model.progress(study, phase);
            window.setTitle(String.format(Locale.ROOT, "%s · %s · u %.4f%s%s",
                TITLE, study.title, progress, slow ? " · ⅛ speed" : "", playing ? "" : " · paused"));
            canvas.repaint();
        }
    }
}
