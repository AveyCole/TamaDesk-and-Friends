/* Arithmetic shared with the existing SPLB32 instructions, from v3cpu.c (CC0). */
static int get_ps(void) { return (NF << 7) | (VF << 6) | (BF << 4) | (DF << 3) | (IF << 2) | (ZF << 1) | CF; }
static void set_ps(int ps) { NF = ps >> 7 & 1; VF = (ps & 0x40) > 0; BF = (ps & 0x10) > 0; DF = (ps & 0x08) > 0; IF = (ps & 0x04) > 0; ZF = (ps & 0x02) > 0; CF = ps & 1; }
static void do_adc(int operand)
{
  int a = A, nv = a + operand + CF;
  if (DF && ((a & 0x0F) + (operand & 0x0F) + CF > 9)) nv += 6;
  VF = ((~(a ^ operand) & (a ^ nv)) >> 7) & 1;
  NF = (nv >> 7) & 1;
  if (DF && nv > 0x99) nv += 0x60;
  ZF = !(nv & 0xFF); CF = nv > 255; A = nv & 0xFF;
}
static void do_sbc(int operand)
{
  int a = A, nv = a - operand - (!CF);
  if (DF) { if ((a & 0x0F) - (operand & 0x0F) - (!CF) < 0) nv -= 6; if (nv < 0) nv -= 0x60; }
  VF = (((a ^ operand) & (a ^ nv)) >> 7) & 1;
  NF = (nv >> 7) & 1; ZF = !(nv & 0xFF); CF = nv >= 0; A = nv & 0xFF;
}
static int op_dummy(void) { return 2; }
