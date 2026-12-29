package dexmite;
/** The pixels, drawn by the C engine. */
public final class Screen {
  public static final int W = 360, H = 640;
  /** Set to redraw, or to measure and redraw, on the next tick. */
  public static boolean dirty = true, relayout = true;
  public static native void rect(int x, int y, int w, int h, float radius, int color);
  public static native void text(String s, int x, int y, int scale, int color);
  public static native void clip(int l, int t, int r, int b);
}
