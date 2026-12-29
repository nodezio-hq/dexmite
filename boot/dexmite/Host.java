package dexmite;
import android.app.Activity;
import android.graphics.Canvas;
import android.view.View;
/** Called by the C engine to start the app and pass on time and touches. */
final class Host {
  private static Activity act;
  static void start(Activity a) {
    act = a;
    a.lifecycle(0);
    a.lifecycle(1);
    a.lifecycle(2);
  }
  static boolean tick() {
    android.os.Handler.drain();
    if (!Screen.dirty && !Screen.relayout)
      return false;
    View v = act.root;
    if (v != null && Screen.relayout) {
      v.measure(View.MeasureSpec.EXACTLY | Screen.W, View.MeasureSpec.EXACTLY | Screen.H);
      v.layout(0, 0, Screen.W, Screen.H);
    }
    Screen.dirty = Screen.relayout = false;
    Screen.clip(0, 0, Screen.W, Screen.H);
    Screen.rect(0, 0, Screen.W, Screen.H, 0, 0xfffafafa);
    if (v != null)
      v.draw(new Canvas());
    Screen.clip(0, 0, Screen.W, Screen.H);
    android.widget.Toast.paint();
    return true;
  }
  static void touch(int action, int x, int y) {
    if (act.root == null)
      return;
    if (action == 0) {
      View.touched = null;
      act.root.pick(action, x, y);
    } else if (View.touched != null)
      View.touched.send(action, x, y);
    if (action == 1)
      View.touched = null;
  }
}
