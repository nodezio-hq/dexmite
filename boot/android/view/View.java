package android.view;
import android.content.Context;
import android.graphics.*;
public class View {
  public interface OnClickListener {
    void onClick(View v);
  }
  public interface OnTouchListener {
    boolean onTouch(View v, MotionEvent e);
  }
  public static final int VISIBLE = 0, INVISIBLE = 4, GONE = 8;
  public static class MeasureSpec {
    public static final int UNSPECIFIED = 0, EXACTLY = 1 << 30, AT_MOST = 2 << 30;
    public static int getMode(int s) { return s & 3 << 30; }
    public static int getSize(int s) { return s & ~(3 << 30); }
    public static int makeMeasureSpec(int size, int mode) { return Math.max(size, 0) | mode; }
  }
  /** The view that took the current touch and gets the rest of it. */
  public static View touched;
  final Context ctx;
  int l, t, w, h, mw, mh, vis, id, bg;
  float radius;
  boolean pressed, clickable, enabled = true;
  ViewGroup parent;
  ViewGroup.LayoutParams lp;
  OnClickListener click;
  OnTouchListener touch;
  Object tag;
  protected int pl, pt, pr, pb;
  public View(Context c) { ctx = c; }
  public Context getContext() { return ctx; }
  public void setId(int i) { id = i; }
  public int getId() { return id; }
  public void setTag(Object o) { tag = o; }
  public Object getTag() { return tag; }
  @SuppressWarnings({"unchecked"})
  public <T extends View> T findViewById(int i) {
    return id == i ? (T) this : null;
  }
  public void setLayoutParams(ViewGroup.LayoutParams p) {
    lp = p;
    requestLayout();
  }
  public ViewGroup.LayoutParams getLayoutParams() { return lp; }
  public void setPadding(int a, int b, int c, int d) {
    pl = a;
    pt = b;
    pr = c;
    pb = d;
    requestLayout();
  }
  public void setBackgroundColor(int c) {
    bg = c;
    invalidate();
  }
  protected void setCorner(float r) { radius = r; }
  public void setVisibility(int v) {
    vis = v;
    requestLayout();
  }
  public int getVisibility() { return vis; }
  public void setEnabled(boolean e) {
    enabled = e;
    invalidate();
  }
  public boolean isEnabled() { return enabled; }
  public boolean isPressed() { return pressed; }
  public void setOnClickListener(OnClickListener c) {
    click = c;
    clickable = true;
  }
  public void setOnTouchListener(OnTouchListener c) { touch = c; }
  public boolean performClick() {
    if (click == null)
      return false;
    click.onClick(this);
    return true;
  }
  public void invalidate() { dexmite.Screen.dirty = true; }
  public void postInvalidate() { invalidate(); }
  public void requestLayout() { dexmite.Screen.relayout = true; }
  public boolean post(Runnable r) { return new android.os.Handler().post(r); }
  public boolean postDelayed(Runnable r, long ms) { return new android.os.Handler().postDelayed(r, ms); }
  public int getWidth() { return w; }
  public int getHeight() { return h; }
  public int getLeft() { return l; }
  public int getTop() { return t; }
  public int getMeasuredWidth() { return mw; }
  public int getMeasuredHeight() { return mh; }
  public final void measure(int ws, int hs) { onMeasure(ws, hs); }
  protected void onMeasure(int ws, int hs) {
    setMeasuredDimension(MeasureSpec.getSize(ws), MeasureSpec.getSize(hs));
  }
  protected final void setMeasuredDimension(int a, int b) {
    mw = a;
    mh = b;
  }
  public static int resolveSize(int size, int spec) {
    int m = MeasureSpec.getMode(spec), s = MeasureSpec.getSize(spec);
    return m == MeasureSpec.EXACTLY ? s : m == MeasureSpec.AT_MOST ? Math.min(size, s) : size;
  }
  public void layout(int a, int b, int c, int d) {
    int ow = w, oh = h;
    l = a;
    t = b;
    w = c - a;
    h = d - b;
    if (w != ow || h != oh)
      onSizeChanged(w, h, ow, oh);
    onLayout(true, a, b, c, d);
  }
  protected void onLayout(boolean ch, int a, int b, int c, int d) {}
  protected void onSizeChanged(int a, int b, int c, int d) {}
  protected void onDraw(Canvas c) {}
  protected void dispatchDraw(Canvas c) {}
  public void draw(Canvas c) {
    if (vis != VISIBLE)
      return;
    c.save();
    c.translate(l, t);
    if (c.clipRect(0, 0, w, h)) {
      if (bg != 0) {
        Paint p = new Paint();
        p.setColor(bg);
        c.drawRoundRect(0, 0, w, h, radius, radius, p);
        if (pressed && clickable) {
          p.setColor(0x33000000);
          c.drawRoundRect(0, 0, w, h, radius, radius, p);
        }
      }
      onDraw(c);
      dispatchDraw(c);
    }
    c.restore();
  }
  public boolean pick(int a, float x, float y) {
    return vis == VISIBLE && x >= l && y >= t && x < l + w && y < t + h && down(x - l, y - t);
  }
  boolean down(float x, float y) {
    if (!enabled)
      return clickable;
    if (event(new MotionEvent(0, x, y))) {
      touched = this;
      return true;
    }
    return false;
  }
  private boolean event(MotionEvent e) { return touch != null && touch.onTouch(this, e) || onTouchEvent(e); }
  public void send(int a, float x, float y) {
    for (View v = this; v != null; v = v.parent) {
      x -= v.l;
      y -= v.t;
    }
    event(new MotionEvent(a, x, y));
  }
  public boolean onTouchEvent(MotionEvent e) {
    if (!clickable)
      return false;
    boolean in = e.getX() >= 0 && e.getY() >= 0 && e.getX() < w && e.getY() < h;
    if (e.getAction() == MotionEvent.ACTION_UP) {
      boolean go = pressed && in;
      pressed = false;
      if (go)
        performClick();
    } else
      pressed = in;
    invalidate();
    return true;
  }
}
