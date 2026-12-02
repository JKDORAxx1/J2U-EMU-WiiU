package java.lang.ref;
/** Referencia "débil" simplificada: la VM no distingue referencias débiles, así que se guarda un enlace normal. */
public abstract class Reference {
  Object referent;
  Reference(Object r) { referent = r; }
  public Object get() { return referent; }
  public void clear() { referent = null; }
}
