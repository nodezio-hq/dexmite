package android.widget;
import android.graphics.*;
public class Toast {
  public static final int LENGTH_SHORT = 0, LENGTH_LONG = 1;
  private static String cur;
  private static int gen;
  private final String s;
  private final int len;
  private Toast(String t, int l) {
    s = t;
    len = l;
  }
  public static Toast makeText(android.content.Context c, CharSequence t, int l) {
    return new Toast(t.toString(), l);
  }
  public void show() {
    cur = s;
    final int me = ++gen;
    dexmite.Screen.dirty = true;
    new android.os.Handler().postDelayed(new Runnable() {
      public void run() {
        if (me == gen) {
          cur = null;
          dexmite.Screen.dirty = true;
        }
      }
    }, len == 0 ? 2000 : 3500);
  }
  public static void paint() {
    if (cur == null)
      return;
    Canvas c = new Canvas();
    Paint p = new Paint();
    p.setTextSize(16);
    float w = p.measureText(cur) + 40;
    p.setColor(0xee323232);
    c.drawRoundRect(180 - w / 2, 560, 180 + w / 2, 600, 20, 20, p);
    p.setColor(-1);
    p.setTextAlign(Paint.Align.CENTER);
    c.drawText(cur, 180, 586, p);
  }
}
