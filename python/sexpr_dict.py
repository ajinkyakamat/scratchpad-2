from dataclasses import dataclass, field
from typing import Any, Dict, List

@dataclass
class Repeat:
    list: list

@dataclass
class Stream:
    buffer: str
    position: int = 0

    def consume(self):
        self.position = self.position + 1
    
    def peek(self) -> str:
        return self.buffer[self.position]
    
    def print_remaining(self):
        print(self.buffer[self.position:-1])

    def has_next(self) -> bool:
        return len(self.buffer) != self.position

def consume_whitespace(stream: Stream) -> str:
    while (c := stream.peek()).isspace():
        stream.consume()

    return stream.peek()

def expect_token(stream: Stream) -> str:
    token = ""

    is_token_character = lambda c : c.isalpha() or c == '_'

    while is_token_character(c:= stream.peek()):
        token = token + c
        stream.consume()

    return token

def expect_string(stream: Stream) -> str:
    stream.consume()

    string = ""
    while True:
        c = stream.peek()
        if c == '"':
            break
        elif c == '\\':
            stream.consume()
            string = string + chr(92)
            c = stream.peek()

        string = string + c
        stream.consume()

    stream.consume()

    return f'"{string}"'

def expect_number(stream: Stream) -> int | float:
    
    number = ""
    multiplier = 1
    is_float = False
    if stream.peek() == '-':
        multiplier = -1
        stream.consume()

    is_digit_or_dot = lambda c : c.isnumeric() or c == '.'

    while is_digit_or_dot(c:= stream.peek()):
        number = number + c
        stream.consume()

        if c == '.':
            is_float = True

    number = number

    if is_float:
        return multiplier*float(number)
    else:
        return multiplier*int(number)

def parse(stream: Stream) -> dict | str | int | float:
    c = consume_whitespace(stream)
    if c == '(':
        stream.consume()
        token = expect_token(stream)
        children : Dict = {}
        index: int = 0

        while (c:= consume_whitespace(stream)) != ')':
            expression = parse(stream)
            if isinstance(expression, dict):
                for k, v in expression.items():
                    if k in children: 
                        child = children[k]
                        if isinstance(child, Repeat):
                            child.list.append(v)
                        else:
                            children[k] = Repeat([child, v])
                    else:
                        children[k] = v
            else:
                children[index] = expression
                index = index + 1

        stream.consume()

        if len(children) == 1:
            try:
                return {token: children[0]}
            except KeyError as _:
                pass

        is_list : bool = all(isinstance(key, int) for key in children.keys())
        if is_list:
            return {token: list(children.values())}

        return {token: children}
    elif c == '"':
        return expect_string(stream)
    elif c.isnumeric() or c == '-':
        return expect_number(stream)
    elif c.isalpha(): 
        return expect_token(stream)
    else:
        raise RuntimeError("Unkown")
    
def puts(string: str):
    print(string, end='')

def print_pts_children(children, indent):
    for key, value in children.items():
        if key == 'xy':
            for i, points in enumerate(value.list):
                print_token_child(key, points, indent, i == 0)
                if(i+1 != len(value.list)):
                    puts(" ")
        else:
            RuntimeError(f'pts cannot have childrent other than xy found {key}')


def print_token_child(token, child, indent, start_on_new_line=True):

    if not isinstance(token, int):
        if start_on_new_line:
            if indent != 0:
                puts("\n")
            puts(f'{indent*"\t"}')

        puts(f'({token}')
            

    if token == 'pts':
        print_pts_children(child, indent + 1)
        new_line = True
    else:
        new_line = print_expr(child, indent + 1)
    
    if new_line:
        puts(f'\n{indent*"\t"}')
    
    if not isinstance(token, int):
        puts(')')

def print_expr(expr, indent=0) -> bool:
    if isinstance(expr, dict):
        for token, value in expr.items():
            if isinstance(value, Repeat):
                for element in value.list:
                    print_token_child(token, element, indent)
            else:
                print_token_child(token, value, indent)

        return True
    
    if isinstance(expr, list):
        for value in expr:
            puts(f' {value}')
    elif isinstance(expr, Repeat):
        pass
    else:
        puts(f' {expr}')

    return False


def main():

    with open('/home/ajinkya/src/scratchpad/ptpd-batt-short.kicad_sch') as file:
        stream = Stream(file.read(), 0)
        try:
            parsed = parse(stream)
            # print(parsed)
            print_expr(parsed)
            print()
        except Exception as e:
            print(f'Exception {type(e)} : {e}')
            stream.print_remaining()

        
        

if __name__ == '__main__':
    main()