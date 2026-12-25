from dataclasses import dataclass
from typing import Any

@dataclass
class Token:
    value: str

@dataclass
class Stream:
    buffer: str
    position: int

    def consume(self):
        self.position = self.position + 1
    
    def peek(self) -> str:
        return self.buffer[self.position]
    
    def print_remaining(self):
        print(self.buffer[self.position:-1])

def consume_whitespace(stream: Stream):
    while (c := stream.peek()).isspace():
        stream.consume()

def parse_token(stream: Stream) -> Token:
    token : str = ''
    while True:
        c = stream.peek()
        if c.isalpha() or c == '_':
            token = token + c
            stream.consume()
        else:
            break

    return Token(token)

def parse_string(stream: Stream) -> str:
    # TODO: Handle escape sequence
    stream.consume()
    string : str = ''
    while True:
        c = stream.peek()
        if c == '"':
            break
        elif c == '\\':
            stream.consume()
            c = stream.peek()

        string = string + c
        stream.consume()

    stream.consume()
    return string


def parse_num(stream: Stream) -> float | int:
    number : str = ''
    is_float = False

    while True:
        c = stream.peek()
        if c.isnumeric() or c == '-' or c == '.':

            number = number + c

            if c == '.':
                is_float = True
            stream.consume()
        else:
            break
    
    
    if is_float:
        return float(number)
    else:
        return int(number)

def parse_list(stream: Stream):

    items : list[Any] = []
    stream.consume()
    while True:
        consume_whitespace(stream)
        c = stream.peek()
        if c.isalpha():
            items.append(parse_token(stream))
        elif c == '"':
            items.append(parse_string(stream))
        elif c == '-' or c.isnumeric():
            items.append(parse_num(stream))
        elif c == '(':
            items.append(parse_list(stream))
        elif c == ')':
            stream.consume()
            return items
        else:
            raise RuntimeError(f"Unkown token [which is {c}] encountered during parsing list")
        

def parse(stream: Stream):
    consume_whitespace(stream)
    c = stream.peek()
    if c == '(':
        return parse_list(stream)
    else:
        raise RuntimeError(f"Unkown token [which is {c}] encountered during parsing beginning")

def make_dict(exp):
    # TODO
    key = exp[0]


    if isinstance(exp[1], list):
        type = 'leaf'
        value = {}
    elif len(exp) == 2:
        type = 'single'
        value = exp[1]
    else:
        type = 'arr'
        value = []


    for item in exp[1:]:
        if type == 'leaf':
            k, v = make_dict(item)
            value[k] = v
        elif type == 'arr':
            if isinstance(item, list):
                k, v = make_dict(item)
                value.append({k: v})
            else:
                value.append(item)

    return (key.value, value)

def print_exp(expr : dict, indent : int = 0):
    
    indent_end = False
    for token, values in expr.items():
        print(indent * '\t', end='')
        print(f'({token}', end='')
        if isinstance(values, dict):
            indent_end = True
            print('\n', end='')
            print_exp(values, indent+1)
        elif isinstance(values, int):
            print(' ', end='')
            print(values, end='')
        elif isinstance(values, str):
            print(f' "{values}"', end='')
        elif isinstance(values, list):
            for value in values:
                if isinstance(value, dict):
                    print('\n', end='')
                    print_exp(value, indent+1)
                elif isinstance(value, int):
                    print(' ', end='')
                    print(value, end='')
                elif isinstance(value, str):
                    print(f' "{value}"', end='')
        
        if indent_end:
            print(indent * '\t', end='')
        print(')\n', end='')



def main():
    with open('/home/ajinkya/src/scratchpad/ptpd-batt-short.kicad_sch') as file:
        stream = Stream(file.read(), 0)
        exp = parse(stream)
        # print(exp)
        k, v = make_dict(exp)
        dict = {k:v}
        dict['kicad_sch']['title_block']['company'] = 'der'
        dict['kicad_sch']['title_block']['3d'] = 'burr'
        print(dict['kicad_sch']['title_block']['property'])
        # print(dict['kicad_sch']['title_block']['company'])
        print_exp(dict)

if __name__ == '__main__':
    main()