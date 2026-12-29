package android.graphics;
public class Canvas {
  private float tx, ty;
  private final int[] c = {0, 0, dexmite.Screen.W, dexmite.Screen.H};
  private final java.util.ArrayList<float[]> st = new java.util.ArrayList<float[]>();
  public int getWidth() { return dexmite.Screen.W; }
  public int getHeight() { return dexmite.Screen.H; }
  public int save() {
    st.add(new float[] {tx, ty, c[0], c[1], c[2], c[3]});
    return st.size();
  }
  public void restore() {
    float[] s = st.remove(st.size() - 1);
    tx = s[0];
    ty = s[1];
    for (int i = 0; i < 4; i++) c[i] = (int) s[i + 2];
    apply();
  }
  private void apply() { dexmite.Screen.clip(c[0], c[1], c[2], c[3]); }
  public void translate(float x, float y) {
    tx += x;
    ty += y;
  }
  public boolean clipRect(float l, float t, float r, float b) {
    c[0] = Math.max(c[0], (int) (l + tx));
    c[1] = Math.max(c[1], (int) (t + ty));
    c[2] = Math.min(c[2], (int) (r + tx));
    c[3] = Math.min(c[3], (int) (b + ty));
    apply();
    return c[0] < c[2] && c[1] < c[3];
  }
  public void drawColor(int col) { dexmite.Screen.rect(0, 0, dexmite.Screen.W, dexmite.Screen.H, 0, col); }
  public void drawRect(float l, float t, float r, float b, Paint p) { drawRoundRect(l, t, r, b, 0, 0, p); }
  public void drawRoundRect(float l, float t, float r, float b, float rx, float ry, Paint p) {
    int x = Math.round(l + tx), y = Math.round(t + ty);
    dexmite.Screen.rect(x, y, Math.round(r + tx) - x, Math.round(b + ty) - y, rx, p.getColor());
  }
  public void drawCircle(float x, float y, float r, Paint p) {
    drawRoundRect(x - r, y - r, x + r, y + r, r, r, p);
  }
  public void drawText(String s, float x, float y, Paint p) {
    float w = p.getTextAlign() == Paint.Align.LEFT ? 0 : p.measureText(s);
    if (p.getTextAlign() == Paint.Align.CENTER)
      w /= 2;
    dexmite.Screen.text(
        s, Math.round(x + tx - w), Math.round(y + ty) - 7 * p.scale(), p.scale(), p.getColor());
  }
}
