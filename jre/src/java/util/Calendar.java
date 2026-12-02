package java.util;
/** Calendario gregoriano mínimo (UTC) para MIDP: getInstance, setTime/getTime, get, set. */
public class Calendar {
  public static final int ERA = 0, YEAR = 1, MONTH = 2, WEEK_OF_YEAR = 3, WEEK_OF_MONTH = 4, DATE = 5, DAY_OF_MONTH = 5,
    DAY_OF_YEAR = 6, DAY_OF_WEEK = 7, DAY_OF_WEEK_IN_MONTH = 8, AM_PM = 9, HOUR = 10, HOUR_OF_DAY = 11, MINUTE = 12,
    SECOND = 13, MILLISECOND = 14, ZONE_OFFSET = 15, DST_OFFSET = 16;
  public static final int SUNDAY = 1, MONDAY = 2, TUESDAY = 3, WEDNESDAY = 4, THURSDAY = 5, FRIDAY = 6, SATURDAY = 7;
  public static final int JANUARY = 0, FEBRUARY = 1, MARCH = 2, APRIL = 3, MAY = 4, JUNE = 5, JULY = 6, AUGUST = 7,
    SEPTEMBER = 8, OCTOBER = 9, NOVEMBER = 10, DECEMBER = 11, AM = 0, PM = 1;
  private long time; private int[] f = new int[17]; private boolean ok;
  protected Calendar() { time = System.currentTimeMillis(); }
  public static Calendar getInstance() { return new Calendar(); }
  public static Calendar getInstance(TimeZone z) { return new Calendar(); }
  public final Date getTime() { return new Date(time); }
  public final void setTime(Date d) { time = d.getTime(); ok = false; }
  public long getTimeInMillis() { return time; }
  public void setTimeInMillis(long t) { time = t; ok = false; }
  public TimeZone getTimeZone() { return TimeZone.getDefault(); }
  public void setTimeZone(TimeZone z) {}
  private static boolean leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
  private static final int[] DM = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  private void compute() {
    if (ok) return;
    long ms = time; long days = ms / 86400000L; long rem = ms % 86400000L;
    if (rem < 0) { rem += 86400000L; days--; }
    int y = 1970; long d = days;
    while (d < 0) { y--; d += leap(y) ? 366 : 365; }
    while (true) { int yl = leap(y) ? 366 : 365; if (d < yl) break; d -= yl; y++; }
    f[DAY_OF_YEAR] = (int) d + 1;
    int m = 0;
    while (true) { int dm = DM[m] + (m == 1 && leap(y) ? 1 : 0); if (d < dm) break; d -= dm; m++; }
    f[ERA] = 1; f[YEAR] = y; f[MONTH] = m; f[DAY_OF_MONTH] = (int) d + 1;
    int dow = (int) ((days + 4) % 7); if (dow < 0) dow += 7; f[DAY_OF_WEEK] = dow + 1;
    f[HOUR_OF_DAY] = (int) (rem / 3600000L); f[HOUR] = f[HOUR_OF_DAY] % 12; f[AM_PM] = f[HOUR_OF_DAY] >= 12 ? 1 : 0;
    f[MINUTE] = (int) (rem / 60000L % 60); f[SECOND] = (int) (rem / 1000L % 60); f[MILLISECOND] = (int) (rem % 1000L);
    f[WEEK_OF_YEAR] = (f[DAY_OF_YEAR] - 1) / 7 + 1; f[WEEK_OF_MONTH] = (f[DAY_OF_MONTH] - 1) / 7 + 1; f[DAY_OF_WEEK_IN_MONTH] = (f[DAY_OF_MONTH] - 1) / 7 + 1;
    ok = true;
  }
  public final int get(int field) { if (field < 0 || field > 16) throw new ArrayIndexOutOfBoundsException(); compute(); return f[field]; }
  public final void set(int field, int value) {
    compute(); f[field] = value;
    int y = f[YEAR], mo = f[MONTH]; y += mo / 12; mo %= 12; if (mo < 0) { mo += 12; y--; }
    long days = 0;
    if (y >= 1970) for (int i = 1970; i < y; i++) days += leap(i) ? 366 : 365; else for (int i = y; i < 1970; i++) days -= leap(i) ? 366 : 365;
    for (int i = 0; i < mo; i++) days += DM[i] + (i == 1 && leap(y) ? 1 : 0);
    days += f[DAY_OF_MONTH] - 1;
    int h = field == HOUR ? f[HOUR] + 12 * f[AM_PM] : f[HOUR_OF_DAY];
    time = days * 86400000L + h * 3600000L + f[MINUTE] * 60000L + f[SECOND] * 1000L + f[MILLISECOND];
    ok = false;
  }
  public boolean before(Object o) { return o instanceof Calendar && time < ((Calendar) o).time; }
  public boolean after(Object o) { return o instanceof Calendar && time > ((Calendar) o).time; }
  public boolean equals(Object o) { return o instanceof Calendar && time == ((Calendar) o).time; }
}
