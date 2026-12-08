program Exemple ;
var x , y : integer ;
var c : char ;
begin
  x := 10 ;
  y := x + 2 * 3 ;
  if x <= y then write(x) else write(y) ;
  while x > 0 do x := x - 1 ;
  readln(c) ;
  writeln(y)
end .