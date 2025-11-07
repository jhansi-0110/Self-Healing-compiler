  x = 50
  y = 30
  t0 = x > y
  if_false t0 goto L0
  t1 = x > 100
  if_false t1 goto L2
  result = x
  goto L3
L2:
  result = y
L3:
  goto L1
L0:
  result = 0
L1:
  return result
