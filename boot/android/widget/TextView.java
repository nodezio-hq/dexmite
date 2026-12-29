package android.widget;
import android.content.Context;
import android.graphics.*;
import android.view.*;
public class TextView extends View {
  private CharSequence text = "";
  private final Paint p = new Paint();
  private int g = Gravity.TOP | Gravity.LEFT;
  private java.util.ArrayList<String> lines = new java.util.ArrayList<String>();
  public TextView(Context c) {
    super(c);
    p.setTextSize(14);
    p.setColor(0xff212121);
  }
  public void setText(CharSequence s) {
    text = s == null ? "" : s;
    requestLayout();
  }
  public CharSequence getText() { return text; }
  public void setTextSize(float sp) {
    p.setTextSize(sp);
    requestLayout();
  }
  public void setTextColor(int c) {
    p.setColor(c);
    invalidate();
  }
  public void setGravity(int v) {
    g = v;
    invalidate();
  }
  private void wrap(int width) {
    lines.clear();
    int max = Math.max(1, width / (8 * p.scale()));
    String s = text.toString();
    for (int i = 0; i <= s.length();) {
      int nl = s.indexOf('\n', i);
      if (nl < 0)
        nl = s.length();
      while (nl - i > max) {
        int k = i + max;
        while (k > i && s.charAt(k) != ' ') k--;
        if (k == i) {
          lines.add(s.substring(i, i + max));
          i += max;
        } else {
          lines.add(s.substring(i, k));
          i = k + 1;
        }
      }
      lines.add(s.substring(i, nl));
      i = nl + 1;
    }
  }
  private int lh() { return p.scale() * 11; }
  @Override
  protected void onMeasure(int ws, int hs) {
    wrap(MeasureSpec.getMode(ws) == MeasureSpec.UNSPECIFIED ? 1 << 20 : MeasureSpec.getSize(ws) - pl - pr);
    int m = 0;
    for (String s : lines) m = Math.max(m, s.length());
    setMeasuredDimension(
        resolveSize(m * 8 * p.scale() + pl + pr, ws), resolveSize(lines.size() * lh() + pt + pb, hs));
  }
  @Override
  protected void onDraw(Canvas c) {
    int y = pt + LinearLayout.off(g >> 4 & 7, getHeight() - pt - pb - lines.size() * lh());
    for (String s : lines) {
      c.drawText(s, pl + LinearLayout.off(g & 7, getWidth() - pl - pr - (int) p.measureText(s)),
          y + p.scale() * 9, p);
      y += lh();
    }
  }
}
