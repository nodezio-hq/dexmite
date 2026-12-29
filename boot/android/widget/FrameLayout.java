package android.widget;
import android.content.Context;
import android.view.*;
public class FrameLayout extends ViewGroup {
  public static class LayoutParams extends ViewGroup.MarginLayoutParams {
    public int gravity;
    public LayoutParams(int w, int h) { super(w, h); }
    public LayoutParams(int w, int h, int g) {
      super(w, h);
      gravity = g;
    }
  }
  public FrameLayout(Context c) { super(c); }
  protected ViewGroup.LayoutParams generateDefaultLayoutParams() { return new LayoutParams(-1, -1); }
  @Override
  protected void onMeasure(int ws, int hs) {
    int a = 0, b = 0;
    for (int i = 0; i < getChildCount(); i++) {
      View v = getChildAt(i);
      if (v.getVisibility() == GONE)
        continue;
      ViewGroup.LayoutParams p = v.getLayoutParams();
      int mx = margin(v, 0) + margin(v, 2), my = margin(v, 1) + margin(v, 3);
      v.measure(
          getChildMeasureSpec(ws, pl + pr + mx, p.width), getChildMeasureSpec(hs, pt + pb + my, p.height));
      a = Math.max(a, v.getMeasuredWidth() + mx);
      b = Math.max(b, v.getMeasuredHeight() + my);
    }
    setMeasuredDimension(resolveSize(a + pl + pr, ws), resolveSize(b + pt + pb, hs));
  }
  @Override
  protected void onLayout(boolean ch, int l, int t, int r, int b) {
    for (int i = 0; i < getChildCount(); i++) {
      View v = getChildAt(i);
      int g = v.getLayoutParams() instanceof LayoutParams ? ((LayoutParams) v.getLayoutParams()).gravity : 0,
          vw = v.getMeasuredWidth(), vh = v.getMeasuredHeight(),
          x = pl + margin(v, 0) + LinearLayout.off(g & 7, r - l - pl - pr - vw - margin(v, 0) - margin(v, 2)),
          y = pt + margin(v, 1)
          + LinearLayout.off(g >> 4 & 7, b - t - pt - pb - vh - margin(v, 1) - margin(v, 3));
      v.layout(x, y, x + vw, y + vh);
    }
  }
}
