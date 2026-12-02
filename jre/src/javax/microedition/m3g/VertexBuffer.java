package javax.microedition.m3g;
public class VertexBuffer extends Object3D {
  VertexArray pos, nrm, col; float posScale = 1; float[] posBias = new float[3];
  VertexArray[] tex = new VertexArray[8]; float[] texScale = new float[8]; float[][] texBias = new float[8][3];
  int defColor = 0xFFFFFFFF; int count = -1;
  public VertexBuffer() {}
  private void chk(VertexArray a) { if (count >= 0 && a.getVertexCount() != count) throw new IllegalArgumentException(); }
  public void setPositions(VertexArray a, float scale, float[] bias) {
    if (a == null) { pos = null; return; }
    if (a.getComponentCount() != 3) throw new IllegalArgumentException();
    if (pos == null && col == null && nrm == null) count = a.getVertexCount(); else chk(a);
    pos = a; posScale = scale; posBias[0] = posBias[1] = posBias[2] = 0; if (bias != null) { posBias[0] = bias[0]; posBias[1] = bias[1]; posBias[2] = bias[2]; }
  }
  public void setNormals(VertexArray a) { if (a != null) { if (pos == null && col == null && nrm == null) count = a.getVertexCount(); else chk(a); } nrm = a; }
  public void setColors(VertexArray a) {
    if (a != null) { if (a.getComponentCount() < 3 || a.getComponentType() != 1) throw new IllegalArgumentException(); if (pos == null && col == null && nrm == null) count = a.getVertexCount(); else chk(a); }
    col = a;
  }
  public void setTexCoords(int i, VertexArray a, float scale, float[] bias) {
    if (i < 0 || i >= 8) throw new IndexOutOfBoundsException();
    tex[i] = a; texScale[i] = scale; texBias[i][0] = texBias[i][1] = texBias[i][2] = 0; if (bias != null) { texBias[i][0] = bias[0]; texBias[i][1] = bias[1]; if (bias.length > 2) texBias[i][2] = bias[2]; }
  }
  public VertexArray getPositions(float[] sb) { if (sb != null) { sb[0] = posScale; sb[1] = posBias[0]; sb[2] = posBias[1]; sb[3] = posBias[2]; } return pos; }
  public VertexArray getNormals() { return nrm; }
  public VertexArray getColors() { return col; }
  public VertexArray getTexCoords(int i, float[] sb) { if (sb != null) { sb[0] = texScale[i]; sb[1] = texBias[i][0]; sb[2] = texBias[i][1]; sb[3] = texBias[i][2]; } return tex[i]; }
  public void setDefaultColor(int argb) { defColor = argb; }
  public int getDefaultColor() { return defColor; }
  public int getVertexCount() { return pos != null ? pos.getVertexCount() : (count < 0 ? 0 : count); }
}
