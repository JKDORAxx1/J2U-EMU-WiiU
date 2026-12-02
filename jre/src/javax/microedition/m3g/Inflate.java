package javax.microedition.m3g;
import java.io.IOException;
/** Descompresor DEFLATE/zlib mínimo para las secciones comprimidas de los archivos .m3g. */
final class Inflate {
  private byte[] in; private int ip, inEnd, bitBuf, bitCnt; private byte[] out; private int op;
  static byte[] zlib(byte[] src, int off, int len, int outLen) throws IOException {
    Inflate f = new Inflate(); f.in = src; f.ip = off + 2; f.inEnd = off + len; f.out = new byte[outLen];
    f.run(); return f.out;
  }
  private int bit() throws IOException {
    if (bitCnt == 0) { if (ip >= inEnd) throw new IOException("Truncated deflate data"); bitBuf = in[ip++] & 255; bitCnt = 8; }
    int b = bitBuf & 1; bitBuf >>= 1; bitCnt--; return b;
  }
  private int bits(int n) throws IOException { int v = 0; for (int i = 0; i < n; i++) v |= bit() << i; return v; }
  private static final class Tree { int[] count = new int[16]; int[] sym; }
  private static Tree build(int[] lens, int off, int n) {
    Tree t = new Tree(); t.sym = new int[n];
    for (int i = 0; i < n; i++) t.count[lens[off + i]]++;
    t.count[0] = 0; int[] offs = new int[16];
    for (int i = 1; i < 16; i++) offs[i] = offs[i - 1] + t.count[i - 1];
    for (int i = 0; i < n; i++) if (lens[off + i] != 0) t.sym[offs[lens[off + i]]++] = i;
    return t;
  }
  private int decode(Tree t) throws IOException {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
      code |= bit(); int c = t.count[len];
      if (code - c < first) return t.sym[index + (code - first)];
      index += c; first += c; first <<= 1; code <<= 1;
    }
    throw new IOException("Bad deflate code");
  }
  private static final int[] LB = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
  private static final int[] LE = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
  private static final int[] DB = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
  private static final int[] DE = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
  private void run() throws IOException {
    int last;
    do {
      last = bit(); int type = bits(2);
      if (type == 0) {
        bitCnt = 0; int n = (in[ip] & 255) | ((in[ip + 1] & 255) << 8); ip += 4;
        if (op + n > out.length) throw new IOException("Deflate overflow");
        System.arraycopy(in, ip, out, op, n); ip += n; op += n;
      } else if (type == 1 || type == 2) {
        Tree lt, dt;
        int[] l = new int[320];
        if (type == 1) {
          for (int i = 0; i < 144; i++) l[i] = 8; for (int i = 144; i < 256; i++) l[i] = 9; for (int i = 256; i < 280; i++) l[i] = 7; for (int i = 280; i < 288; i++) l[i] = 8;
          lt = build(l, 0, 288); int[] dl = new int[30]; for (int i = 0; i < 30; i++) dl[i] = 5; dt = build(dl, 0, 30);
        } else {
          int hlit = bits(5) + 257, hdist = bits(5) + 1, hclen = bits(4) + 4;
          int[] order = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
          int[] cl = new int[19]; for (int i = 0; i < hclen; i++) cl[order[i]] = bits(3);
          Tree ct = build(cl, 0, 19); int idx = 0;
          while (idx < hlit + hdist) {
            int sym = decode(ct);
            if (sym < 16) l[idx++] = sym;
            else { int prev = 0, rep; if (sym == 16) { prev = l[idx - 1]; rep = 3 + bits(2); } else if (sym == 17) rep = 3 + bits(3); else rep = 11 + bits(7); while (rep-- > 0) l[idx++] = prev; }
          }
          lt = build(l, 0, hlit); dt = build(l, hlit, hdist);
        }
        for (;;) {
          int sym = decode(lt);
          if (sym < 256) { if (op >= out.length) throw new IOException("Deflate overflow"); out[op++] = (byte) sym; }
          else if (sym == 256) break;
          else {
            sym -= 257; int len = LB[sym] + bits(LE[sym]); int ds = decode(dt); int dist = DB[ds] + bits(DE[ds]);
            if (dist > op || op + len > out.length) throw new IOException("Bad deflate stream");
            for (int i = 0; i < len; i++) { out[op] = out[op - dist]; op++; }
          }
        }
      } else throw new IOException("Bad deflate block");
    } while (last == 0);
  }
}
