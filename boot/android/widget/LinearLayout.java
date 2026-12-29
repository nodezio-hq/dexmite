package android.widget;
import android.content.Context;
import android.view.*;
public class LinearLayout extends ViewGroup {
  public static final int HORIZONTAL = 0, VERTICAL = 1;
  private int o, g = Gravity.TOP | Gravity.LEFT;
  public static class LayoutParams extends ViewGroup.MarginLayoutParams {
    public float weight;
    public int gravity = -1;
    public LayoutParams(int w, int h) { super(w, h); }
    public LayoutParams(int w, int h, float wt) {
      super(w, h);
      weight = wt;
    }
  }
  public LinearLayout(Context c) { super(c); }
  public void setOrientation(int v) {
    o = v;
    requestLayout();
  }
  public void setGravity(int v) {
    g = v;
    requestLayout();
  }
  protected ViewGroup.LayoutParams generateDefaultLayoutParams() {
    return new LayoutParams(o == VERTICAL ? -1 : -2, -2);
  }
  private static float weight(View v) {
    return v.getLayoutParams() instanceof LayoutParams ? ((LayoutParams) v.getLayoutParams()).weight : 0;
  }
  @Override
  protected void onMeasure(int ws, int hs) {
    boolean V = o == VERTICAL;
    int main = V ? hs : ws, cross = V ? ws : hs, pm = V ? pt + pb : pl + pr, pc = V ? pl + pr : pt + pb,
        used = pm, max = 0;
    float tw = 0;
    boolean known = MeasureSpec.getMode(main) != MeasureSpec.UNSPECIFIED;
    for (int pass = 0; pass < 2; pass++) {
      int left = MeasureSpec.getSize(main) - used;
      float wl = tw;
      for (int i = 0; i < getChildCount(); i++) {
        View v = getChildAt(i);
        if (v.getVisibility() == GONE)
          continue;
        ViewGroup.LayoutParams p = v.getLayoutParams();
        float wt = known ? weight(v) : 0;
        int mm = V ? margin(v, 1) + margin(v, 3) : margin(v, 0) + margin(v, 2),
            mc = V ? margin(v, 0) + margin(v, 2) : margin(v, 1) + margin(v, 3), dm = V ? p.height : p.width,
            dc = V ? p.width : p.height, sm;
        if (pass == 0) {
          used += mm;
          if (wt > 0) {
            tw += wt;
            if (dm == 0)
              continue;
          }
          sm = getChildMeasureSpec(main, used, dm);
        } else {
          if (wt <= 0)
            continue;
          int share = (int) (left * wt / wl);
          left -= share;
          wl -= wt;
          int base = dm == 0 ? 0 : V ? v.getMeasuredHeight() : v.getMeasuredWidth();
          sm = MeasureSpec.makeMeasureSpec(base + share, MeasureSpec.EXACTLY);
          used -= base;
        }
        int sc = getChildMeasureSpec(cross, pc + mc, dc);
        v.measure(V ? sc : sm, V ? sm : sc);
        used += V ? v.getMeasuredHeight() : v.getMeasuredWidth();
        max = Math.max(max, mc + (V ? v.getMeasuredWidth() : v.getMeasuredHeight()));
      }
      if (tw == 0)
        break;
    }
    int a = resolveSize(used, main), b = resolveSize(max + pc, cross);
    setMeasuredDimension(V ? b : a, V ? a : b);
  }
  @Override
  protected void onLayout(boolean ch, int l, int t, int r, int b) {
    boolean V = o == VERTICAL;
    int W = r - l - pl - pr, H = b - t - pt - pb, sum = 0;
    for (int i = 0; i < getChildCount(); i++) {
      View v = getChildAt(i);
      if (v.getVisibility() != GONE)
        sum += V ? v.getMeasuredHeight() + margin(v, 1) + margin(v, 3)
                 : v.getMeasuredWidth() + margin(v, 0) + margin(v, 2);
    }
    int x = pl, y = pt;
    if (V)
      y += off(g >> 4 & 7, H - sum);
    else
      x += off(g & 7, W - sum);
    for (int i = 0; i < getChildCount(); i++) {
      View v = getChildAt(i);
      if (v.getVisibility() == GONE)
        continue;
      int vw = v.getMeasuredWidth(), vh = v.getMeasuredHeight(),
          cg = v.getLayoutParams() instanceof LayoutParams
              && ((LayoutParams) v.getLayoutParams()).gravity != -1
          ? ((LayoutParams) v.getLayoutParams()).gravity
          : g,
          vx, vy;
      if (V) {
        vx = pl + margin(v, 0) + off(cg & 7, W - vw - margin(v, 0) - margin(v, 2));
        vy = y + margin(v, 1);
        y = vy + vh + margin(v, 3);
      } else {
        vy = pt + margin(v, 1) + off(cg >> 4 & 7, H - vh - margin(v, 1) - margin(v, 3));
        vx = x + margin(v, 0);
        x = vx + vw + margin(v, 2);
      }
      v.layout(vx, vy, vx + vw, vy + vh);
    }
  }
  static int off(int g, int free) { return g == 1 ? free / 2 : g == 5 ? free : 0; }
}
