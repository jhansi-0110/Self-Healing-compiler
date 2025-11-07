  x = 15
  y = 20
  t0 = x < y
  if_false t0 goto L0
  result = 1
  goto L1
L0:
  t1 = x == y
  if_false t1 goto L2
  result = 0
  goto L3
L2:
  result = 2
L3:
L1:
  return result
