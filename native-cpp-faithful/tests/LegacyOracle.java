import java.awt.Graphics;
import java.awt.Image;
import java.awt.image.BufferedImage;
import java.io.PrintWriter;
import java.nio.file.Files;
import java.nio.file.Path;
import javax.imageio.ImageIO;

/** Headless harness for CFR cal2panel, Ctm, eint and efloat, not the desktop rewrite. */
public final class LegacyOracle {
    static Path assets;
    static Image image(String name) throws Exception { return ImageIO.read(assets.resolve(name+".gif").toFile()); }
    public static void main(String[] args) throws Exception {
        assets=Path.of(args[2]); Path output=Path.of(args[1]); Files.createDirectories(output);
        Image[] r=new Image[10], b=new Image[10];
        for(int i=0;i<10;i++) { r[i]=image("r"+i); b[i]=image("b"+i); }
        Image maeda=image("maeda2"), shiseido=image("shiseido");
        BufferedImage atlas=new BufferedImage(400,400,BufferedImage.TYPE_INT_RGB);
        Graphics ag=atlas.getGraphics();
        for(int i=0;i<10;i++) { ag.drawImage(b[i],10+20*i,20,null); ag.drawImage(r[i],10+20*i,60,null); }
        ag.drawImage(maeda,10,100,null); ag.drawImage(shiseido,50,100,null); ag.dispose();
        ImageIO.write(atlas,"png",output.resolve("decoded-assets.png").toFile());
        cal2panel p=new cal2panel(shiseido,maeda,r,b); p.setSize(400,400);
        for(String line:Files.readAllLines(Path.of(args[0]))) {
            if(line.isBlank() || line.startsWith("#")) continue;
            String[] f=line.split("\\s+"); TestClock.time=Long.parseLong(f[0]);
            p.mx=Integer.parseInt(f[1]); p.my=Integer.parseInt(f[2]);
            for(int i=0;i<Integer.parseInt(f[3]);i++) p.mouseUp(null,p.mx,p.my);
            TestClock.month=Integer.parseInt(f[4]); TestClock.day=Integer.parseInt(f[5]);
            BufferedImage frame=new BufferedImage(400,400,BufferedImage.TYPE_INT_RGB);
            Graphics g=frame.getGraphics();
            if(!f[6].equals("-")) TestClock.geometry=new PrintWriter(Files.newBufferedWriter(output.resolve(f[6]+".geometry")));
            p.redraw(g); g.dispose();
            if(TestClock.geometry!=null) { TestClock.geometry.close(); TestClock.geometry=null; ImageIO.write(frame,"png",output.resolve(f[6]+".png").toFile()); }
        }
    }
}
