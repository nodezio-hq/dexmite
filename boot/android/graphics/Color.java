package android.graphics;
public class Color {
  public static final int BLACK = 0xff000000, WHITE = 0xffffffff, RED = 0xffff0000, GREEN = 0xff00ff00,
                          BLUE = 0xff0000ff, GRAY = 0xff888888, DKGRAY = 0xff444444, LTGRAY = 0xffcccccc,
                          YELLOW = 0xffffff00, CYAN = 0xff00ffff, MAGENTA = 0xffff00ff, TRANSPARENT = 0;
  public static int rgb(int r, int g, int b) { return argb(255, r, g, b); }
  public static int argb(int a, int r, int g, int b) { return a << 24 | r << 16 | g << 8 | b; }
  public static int parseColor(String s) {
    if (s.startsWith("#") && (s.length() == 7 || s.length() == 9)) {
      long v = Long.parseLong(s.substring(1), 16);
      return (int) (s.length() == 7 ? v | 0xff000000L : v);
    }
    throw new IllegalArgumentException("Unknown color");
  }
}
