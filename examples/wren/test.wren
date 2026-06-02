import "ifj25" for Ifj

class Program {
    static main() {
        var text
        text= "Hello"
        var len
        len = Ifj.length(text)
        Ifj.write(len)  // Vypíše: 5
    }
}
