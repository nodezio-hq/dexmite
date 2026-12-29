package dexmite;
import android.app.Activity;
import android.graphics.Canvas;
import android.view.*;
/** Bridge between the C host and the Android framework. */
public final class Host {
  public static final int W = 360, H = 640;
  public static Activity act;
  public static boolean dirty = true, relayout = true;
  static View down;
  public static native void rect(int x, int y, int w, int h, float radius, int color);
  public static native void text(String s, int x, int y, int scale, int color);
  public static native void clip(int l, int t, int r, int b);
  static void start(Activity a) {
    act = a;
    a.lifecycle(0);
    a.lifecycle(1);
    a.lifecycle(2);
  }
  static boolean tick() {
    android.os.Handler.drain();
    if (!dirty && !relayout)
      return false;
    View v = act.root;
    if (v != null && relayout) {
      v.measure(View.MeasureSpec.EXACTLY | W, View.MeasureSpec.EXACTLY | H);
      v.layout(0, 0, W, H);
    }
    dirty = relayout = false;
    clip(0, 0, W, H);
    rect(0, 0, W, H, 0, 0xfffafafa);
    if (v != null)
      v.draw(new Canvas());
    clip(0, 0, W, H);
    android.widget.Toast.paint();
    return true;
  }
  static void touch(int action, int x, int y) {
    if (act.root == null)
      return;
    if (action == 0)
      down = null;
    if (action == 0)
      act.root.pick(action, x, y);
    else if (down != null)
      down.send(action, x, y);
    if (action == 1)
      down = null;
  }
  public static void capture(View v) { down = v; }
}
