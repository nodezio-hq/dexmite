package android.view;
import android.content.Context;
public abstract class ViewGroup extends View {
  public static class LayoutParams {
    public static final int MATCH_PARENT = -1, FILL_PARENT = -1, WRAP_CONTENT = -2;
    public int width, height;
    public LayoutParams(int w, int h) {
      width = w;
      height = h;
    }
  }
  public static class MarginLayoutParams extends LayoutParams {
    public int leftMargin, topMargin, rightMargin, bottomMargin;
    public MarginLayoutParams(int w, int h) { super(w, h); }
    public void setMargins(int l, int t, int r, int b) {
      leftMargin = l;
      topMargin = t;
      rightMargin = r;
      bottomMargin = b;
    }
  }
  private final java.util.ArrayList<View> kids = new java.util.ArrayList<View>();
  public ViewGroup(Context c) { super(c); }
  protected abstract LayoutParams generateDefaultLayoutParams();
  public void addView(View v) {
    addView(v, v.getLayoutParams() == null ? generateDefaultLayoutParams() : v.getLayoutParams());
  }
  public void addView(View v, int w, int h) {
    LayoutParams p = generateDefaultLayoutParams();
    p.width = w;
    p.height = h;
    addView(v, p);
  }
  public void addView(View v, LayoutParams p) {
    if (v.parent != null)
      throw new IllegalStateException("The specified child already has a parent.");
    v.parent = this;
    v.lp = p;
    kids.add(v);
    requestLayout();
  }
  public void removeView(View v) {
    if (kids.remove(v))
      v.parent = null;
    requestLayout();
  }
  public void removeAllViews() {
    for (View v : kids) v.parent = null;
    kids.clear();
    requestLayout();
  }
  public int getChildCount() { return kids.size(); }
  public View getChildAt(int i) { return i < 0 || i >= kids.size() ? null : kids.get(i); }
  @Override
  public <T extends View> T findViewById(int i) {
    T r = super.<T>findViewById(i);
    for (int k = 0; r == null && k < kids.size(); k++) r = kids.get(k).<T>findViewById(i);
    return r;
  }
  @Override
  protected void dispatchDraw(android.graphics.Canvas c) {
    for (int i = 0; i < kids.size(); i++) kids.get(i).draw(c);
  }
  @Override
  boolean down(float x, float y) {
    for (int i = kids.size() - 1; i >= 0; i--)
      if (kids.get(i).pick(0, x, y))
        return true;
    return super.down(x, y);
  }
  protected static int margin(View v, int side) {
    if (!(v.lp instanceof MarginLayoutParams))
      return 0;
    MarginLayoutParams p = (MarginLayoutParams) v.lp;
    return side == 0 ? p.leftMargin : side == 1 ? p.topMargin : side == 2 ? p.rightMargin : p.bottomMargin;
  }
  public static int getChildMeasureSpec(int spec, int used, int dim) {
    int m = MeasureSpec.getMode(spec), s = Math.max(0, MeasureSpec.getSize(spec) - used);
    if (dim >= 0)
      return MeasureSpec.makeMeasureSpec(dim, MeasureSpec.EXACTLY);
    if (m == MeasureSpec.UNSPECIFIED)
      return 0;
    return MeasureSpec.makeMeasureSpec(s, dim == -1 ? m : MeasureSpec.AT_MOST);
  }
}
