# Source - https://codereview.stackexchange.com/q/301002
# Posted by PythonConnaseur, modified by community. See post 'Timeline' for change history
# Retrieved 2026-03-03, License - CC BY-SA 4.0

# Dictionary_of_words.py

import itertools

def strip_non_alpha(word: str) -> str:
    return ''.join(char for char in word if char.isalpha())

def main():
    with open("/home/ajinkya/src/scratchpad/python/unique_words.txt",encoding='utf8') as f:
        dictionary = set(strip_non_alpha(word).lower() for word in itertools.chain.from_iterable(line.strip().split() for line in f))

        print(dictionary)


if __name__ == '__main__':
    main()