  a = 5
  b = 10
  t0 = a + b
  c = t0
  t1 = c > 10
  if_false t1 goto L0
  t2 = c * 2
  d = t2
  return d
  goto L1
L0:
  return c
L1:
