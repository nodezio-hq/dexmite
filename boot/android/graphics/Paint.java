package android.graphics;
public class Paint {
  public static final int ANTI_ALIAS_FLAG = 1;
  public enum Align { LEFT, CENTER, RIGHT }
  private int color = 0xff000000;
  private float size = 12;
  private Align align = Align.LEFT;
  public Paint() {}
  public Paint(int flags) {}
  public void setAntiAlias(boolean b) {}
  public void setColor(int c) { color = c; }
  public int getColor() { return color; }
  public void setTextSize(float s) { size = s; }
  public float getTextSize() { return size; }
  public void setTextAlign(Align a) { align = a; }
  public Align getTextAlign() { return align; }
  public int scale() { return Math.max(1, Math.round(size / 8)); }
  public float measureText(String s) { return s.length() * 8 * scale(); }
}
