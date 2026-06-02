import "ifj25" for Ifj

class Program {
  static main() {
    var a = 3
    var b = 2
    __c = b * 2
    foo(a, __c)
  }

  static foo(x, y) {
    var z
    z = x + y
    Ifj.write(z)
  }

  static unicorn { return 42 }
  static unicorn=(val) {
    __c = val
  }
}
