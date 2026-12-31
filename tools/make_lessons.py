"""Writes apps/<name>/lessons.json: the starter lessons of the English, Arabic and Typing packages.
Run from the project folder:  python3 tools/make_lessons.py
A lesson's cards are played in order. Card kinds: learn (read, then Next), choice (pick one), type (write it),
order (tap the pieces in order) and drill (type a line, judged on accuracy and speed)."""
import json, os

LESSONS = []

def lesson(app, ident, level, title, xp, mins, cards):
    LESSONS.append({"id": ident, "app": app, "track": {"english": "English", "arabic": "Arabic", "typing": "Typing"}[app],
                    "level": level, "title": title, "xp": xp, "mins": mins, "cards": cards})

def L(text, big="", code=""):
    card = {"type": "learn", "text": text}
    if big: card["big"] = big
    if code: card["code"] = code
    return card

def C(q, answer, *others, big=""):
    card = {"type": "choice", "q": q, "options": [answer, *others], "answer": answer}
    if big: card["big"] = big
    return card

def T(q, answer):
    return {"type": "type", "q": q, "answer": answer}

def O(q, answer, *extra, sep=" ", big=""):
    pieces = answer.split(" ")
    card = {"type": "order", "q": q, "tiles": pieces + list(extra), "sep": sep, "answer": sep.join(pieces)}
    if big: card["big"] = big
    return card

def D(q, text, wpm, acc):
    return {"type": "drill", "q": q, "text": text, "wpm": wpm, "acc": acc}

# ---------------------------------------------------------------- English
lesson("english", "en1", 1, "Hello and goodbye", 15, 5, [
    L("We say hello in the morning with 'Good morning'. In the afternoon it is 'Good afternoon', and before sleep it is 'Good night'."),
    C("It is 8 in the morning. What do you say?", "Good morning", "Good night", "Good evening"),
    C("Someone says 'How are you?' Which answer fits?", "I am fine, thank you.", "I am ten o'clock.", "It is a table."),
    T("Finish the word: Good___ (you say it when you leave)", "bye"),
    O("Put the words in order.", "My name is Sara"),
    C("Which is a polite way to ask for water?", "Could I have some water, please?", "Water. Now.", "You water me."),
])
lesson("english", "en2", 1, "A, an and the", 15, 6, [
    L("Use 'a' before a consonant sound and 'an' before a vowel sound (a, e, i, o, u). Use 'the' for one particular thing.", code="a book\nan apple\nthe sun"),
    C("Choose: ___ orange", "an", "a"),
    C("Choose: ___ car", "a", "an"),
    C("Choose: ___ moon is bright tonight.", "The", "A", "An"),
    T("a or an: ___ elephant", "an"),
    C("'An hour' is right because", "the h is silent, so it starts with a vowel sound", "h is a vowel", "hour is plural"),
])
lesson("english", "en3", 1, "One and many", 15, 6, [
    L("Most words add -s for more than one. Words ending in s, x, ch or sh add -es. A few change completely.", code="cat  cats\nbox  boxes\nchild  children"),
    T("Plural of 'box'", "boxes"),
    T("Plural of 'child'", "children"),
    C("Plural of 'baby'", "babies", "babys", "babyes"),
    C("Plural of 'foot'", "feet", "foots", "feets"),
    T("Plural of 'watch'", "watches"),
])
lesson("english", "en4", 2, "Every day", 20, 7, [
    L("For habits we use the present simple. With he, she or it the verb takes -s.", code="I play.\nShe plays.\nThey go.\nHe goes."),
    C("She ___ to school by bus.", "goes", "go", "going"),
    C("We ___ football on Friday.", "play", "plays", "playing"),
    T("Fill in: The baby ___ (sleep) a lot.", "sleeps"),
    O("Make a question.", "Do you like mangoes"),
    C("Choose the negative: He ___ like noise.", "does not", "do not", "is not"),
])
lesson("english", "en5", 2, "Right now", 20, 7, [
    L("For something happening now use am, is or are and the verb with -ing.", code="I am reading.\nShe is writing.\nThey are running."),
    C("Look! The bird ___ flying.", "is", "are", "am"),
    C("I ___ learning English.", "am", "is", "are"),
    T("Add -ing to 'run'", "running"),
    T("Add -ing to 'write'", "writing"),
    O("Put the words in order.", "They are playing in the garden"),
])
lesson("english", "en6", 2, "Yesterday", 20, 7, [
    L("For finished things use the past simple. Many verbs add -ed. Common ones change.", code="walk  walked\ngo  went\nsee  saw"),
    T("Past of 'play'", "played"),
    T("Past of 'go'", "went"),
    C("Past of 'buy'", "bought", "buyed", "brought"),
    C("Yesterday I ___ a rainbow.", "saw", "see", "seen"),
    O("Put the words in order.", "We visited our grandmother last week"),
])
lesson("english", "en7", 3, "Where is it?", 25, 8, [
    L("Prepositions say where or when: in the box, on the table, under the bed. For time: at 5 o'clock, on Monday, in June."),
    C("The cat is ___ the table. It is below it.", "under", "on", "over"),
    C("School starts ___ eight o'clock.", "at", "on", "in"),
    C("My birthday is ___ March.", "in", "on", "at"),
    C("We visit family ___ Friday afternoon.", "on", "in", "at"),
    T("The keys are ___ the drawer. (inside)", "in"),
])
lesson("english", "en8", 3, "Comparing", 25, 8, [
    L("Short words add -er and -est. Long words use more and most. Good becomes better, best.", code="tall  taller  tallest\ncareful  more careful\ngood  better  best"),
    T("Comparative of 'big'", "bigger"),
    C("This road is ___ than that one.", "longer", "longest", "more long"),
    C("Which is correct?", "more interesting", "interestinger", "most interestinger"),
    T("Superlative of 'good'", "best"),
    O("Put the words in order.", "Mount Everest is the highest mountain"),
])
lesson("english", "en9", 3, "Capitals and full stops", 25, 8, [
    L("A sentence starts with a capital letter and ends with a full stop, a question mark or an exclamation mark. Names, days and months take capitals."),
    C("Which is written correctly?", "On Monday, Amir went to Dhaka.", "on monday, amir went to dhaka.", "On monday, Amir went to dhaka."),
    C("A question ends with", "?", ".", ","),
    C("Where is the comma right?", "I bought rice, eggs and milk.", "I bought, rice eggs and milk.", "I, bought rice eggs and milk."),
    T("Write this with the right capital: friday", "Friday"),
    C("'Its' and 'it's': The dog wagged ___ tail.", "its", "it's"),
])
lesson("english", "en10", 4, "Read and answer", 30, 10, [
    L("Read slowly, then answer. You can look back at the words above the question.", code="Rafi planted a small seed in a pot.\nHe watered it every morning.\nAfter six days a green shoot came out.\nRafi was so happy that he drew it."),
    C("Where did Rafi plant the seed?", "In a pot", "In a field", "In a cup of water"),
    C("How often did he water it?", "Every morning", "Every evening", "Once a week"),
    T("After how many days did the shoot come out? Write the number.", "6"),
    C("Why was Rafi happy?", "His seed had started to grow", "He got a new pot", "It was a holiday"),
    O("Make the sentence from the story.", "He watered it every morning"),
])

# ---------------------------------------------------------------- Arabic
LETTERS = [("ا", "alif", "a long 'aa', or carries a vowel"), ("ب", "baa", "b"), ("ت", "taa", "t"), ("ث", "thaa", "th as in 'think'"),
           ("ج", "jeem", "j"), ("ح", "haa", "a breathy h from the throat"), ("خ", "khaa", "kh, like a soft rasp"),
           ("د", "daal", "d"), ("ذ", "dhaal", "th as in 'this'"), ("ر", "raa", "a rolled r"), ("ز", "zaay", "z"),
           ("س", "seen", "s"), ("ش", "sheen", "sh"), ("ص", "saad", "a heavy s"), ("ض", "daad", "a heavy d"),
           ("ط", "taa (heavy)", "a heavy t"), ("ظ", "zaa (heavy)", "a heavy dh"), ("ع", "ayn", "a tight sound from deep in the throat"), ("غ", "ghayn", "gh, like gargling"),
           ("ف", "faa", "f"), ("ق", "qaaf", "a k from far back"), ("ك", "kaaf", "k"), ("ل", "laam", "l"),
           ("م", "meem", "m"), ("ن", "noon", "n"), ("ه", "haa (light)", "h"), ("و", "waaw", "w or a long 'oo'"), ("ي", "yaa", "y or a long 'ee'")]
NAME = {l: n for l, n, _ in LETTERS}

def letters(ident, number, title, chosen, tip):
    cards = [L("Arabic is read from right to left. Say each letter out loud.\n" + tip)]
    for ch in chosen:
        _, name, sound = next(x for x in LETTERS if x[0] == ch)
        cards.append(L("This is " + name + ". It sounds like " + sound + ".", big=ch))
    others = [c for c in NAME if c not in chosen]
    for i, ch in enumerate(chosen):
        wrong = [c for c in chosen if c != ch][:2] + [others[(number * 3 + i) % len(others)]]
        if i % 2 == 0: cards.append(C("What is this letter called?", NAME[ch], *[NAME[w] for w in wrong[:3]], big=ch))
        else: cards.append(C("Which one is " + NAME[ch] + "?", ch, *wrong[:3]))
    lesson("arabic", ident, 1, title, 20, 7, cards)

letters("ar1", 1, "Alif, baa, taa, thaa", ["ا", "ب", "ت", "ث"], "Baa, taa and thaa share a shape. Count the dots: one below, two above, three above.")
letters("ar2", 2, "Jeem, haa, khaa", ["ج", "ح", "خ"], "One shape, told apart by the dot: inside, none, or above.")
letters("ar3", 3, "Daal to zaay", ["د", "ذ", "ر", "ز"], "These letters never join to the letter after them.")
letters("ar4", 4, "Seen to daad", ["س", "ش", "ص", "ض"], "Seen and sheen have small teeth. Saad and daad have a loop.")
letters("ar5", 5, "Taa to ghayn", ["ط", "ظ", "ع", "غ"], "Two pairs. In each, a single dot makes the difference.")
letters("ar6", 6, "Faa to laam", ["ف", "ق", "ك", "ل"], "Faa has one dot above, qaaf has two.")
letters("ar7", 7, "Meem to yaa", ["م", "ن", "ه", "و", "ي"], "The last five letters. After this you know all twenty-eight.")

lesson("arabic", "ar8", 2, "Short vowels (harakat)", 25, 9, [
    L("Small marks give a letter its short vowel. A stroke above is fatha and says 'a'.", big="بَ"),
    L("A stroke below is kasra and says 'i'.", big="بِ"),
    L("A small waw shape above is damma and says 'u'.", big="بُ"),
    C("How do you read this?", "ba", "bi", "bu", big="بَ"),
    C("How do you read this?", "tu", "ta", "ti", big="تُ"),
    C("How do you read this?", "si", "sa", "su", big="سِ"),
    C("Which one says 'ma'?", "مَ", "مِ", "مُ"),
    C("Which mark sits below the letter?", "kasra", "fatha", "damma"),
])
lesson("arabic", "ar9", 2, "Sukun and shadda", 25, 9, [
    L("A small circle above is sukun: the letter has no vowel. Join it to the sound before it.", big="مِنْ"),
    L("The mark like a small w is shadda: say the letter twice, once to close and once to open.", big="أُمّ"),
    C("How do you read this?", "min", "mina", "man", big="مِنْ"),
    C("Which mark means no vowel?", "sukun", "shadda", "fatha"),
    C("Which mark doubles a letter?", "shadda", "sukun", "kasra"),
    C("How do you read this?", "umm", "um", "amm", big="أُمّ"),
    C("How do you read this?", "qul", "qala", "qil", big="قُلْ"),
])
lesson("arabic", "ar10", 3, "Joining letters", 30, 10, [
    L("Inside a word most letters join and change their shape a little. Baa at the start, middle and end:", big="بـ ـبـ ـب"),
    L("Six letters join only to the letter before them: alif, daal, dhaal, raa, zaay and waaw.", big="ا د ذ ر ز و"),
    C("Which letter does not join to the one after it?", "د", "ب", "س"),
    O("Tap the letters to build 'baab' (door), starting with the first sound.", "ب ا ب", sep="", big="بَاب"),
    O("Build 'qalam' (pen).", "ق ل م", sep="", big="قَلَم"),
    O("Build 'walad' (boy).", "و ل د", sep="", big="وَلَد"),
    C("Which word is made of ب ي ت?", "بيت", "تيب", "بنت"),
])

def words(ident, number, title, rows):
    cards = [L("Read each word from right to left, then say its meaning.")]
    cards += [L("'%s' means %s." % (say, mean), big=ar) for ar, say, mean in rows]
    for i, (ar, say, mean) in enumerate(rows):
        wrong = [r for r in rows if r[0] != ar]
        wrong = (wrong[i % len(wrong):] + wrong[:i % len(wrong)])[:2]
        if i % 2 == 0: cards.append(C("What does this word mean?", mean, *[w[2] for w in wrong], big=ar))
        else: cards.append(C("Which word means %s?" % mean, ar, *[w[0] for w in wrong]))
    lesson("arabic", ident, 3, title, 30, 10, cards)

words("ar11", 11, "At home", [("بَيْت", "bayt", "house"), ("بَاب", "baab", "door"), ("كُرْسِيّ", "kursiyy", "chair"), ("مَاء", "maa'", "water"), ("تُفَّاح", "tuffaah", "apples")])
words("ar12", 12, "School and family", [("كِتَاب", "kitaab", "book"), ("قَلَم", "qalam", "pen"), ("مَدْرَسَة", "madrasa", "school"), ("أَب", "ab", "father"), ("أُمّ", "umm", "mother")])
words("ar13", 13, "People and sky", [("وَلَد", "walad", "boy"), ("بِنْت", "bint", "girl"), ("شَمْس", "shams", "sun"), ("قَمَر", "qamar", "moon"), ("نَجْم", "najm", "star")])

# ---------------------------------------------------------------- Typing
def typing(ident, level, title, tip, lines, wpm, acc, xp=20):
    cards = [L(tip)] + [D("Type this line.", text, wpm, acc) for text in lines]
    lesson("typing", ident, level, title, xp, 4 + len(lines), cards)

typing("ty1", 1, "F and J", "Feel the small bumps on F and J. Put your first fingers there and your thumbs on the space bar. Look at the screen, not the keys.",
       ["fff jjj fff jjj", "fj jf fj jf fj", "ff jj fjf jfj"], 6, 90, 15)
typing("ty2", 1, "The home row", "Left hand: A S D F. Right hand: J K L and ;. Each finger goes back home after every key.",
       ["asdf jkl; asdf jkl;", "sad dad ask lad", "a fall; a flask; all fall"], 8, 90)
typing("ty3", 1, "G and H", "Stretch each first finger one key towards the middle, then bring it home.",
       ["fgf jhj fgf jhj", "a glad lass has a flag", "half a glass; a sad gash"], 8, 90)
typing("ty4", 2, "E and I", "E is above D, I is above K. Use the middle fingers.",
       ["ded kik ded kik", "his side; like a field", "she likes his sleek shed"], 10, 92)
typing("ty5", 2, "R, U, T and Y", "R and T belong to the left first finger, U and Y to the right.",
       ["frf juj ftf jyj", "true fruit; dry turf", "the hard dirty trail ahead"], 11, 92)
typing("ty6", 2, "W, O, Q and P", "W and Q are for the left ring and little fingers, O and P for the right.",
       ["sws lol aqa ;p;", "two powerful owls", "people who help others will go far"], 12, 92, 25)
typing("ty7", 3, "V, M, C and comma", "Reach down with the same finger and come back home.",
       ["fvf jmj dcd k,k", "give me five, come via a cave", "the calm camel tasted cold milk"], 13, 92, 25)
typing("ty8", 3, "Z, X, B, N and full stop", "The last letters. N and B are for the first fingers.",
       ["aza sxs fbf jnj l.l", "a brown box. a lazy zebra.", "seven clever bees buzz by the barn."], 14, 93, 25)
typing("ty9", 4, "Capital letters", "Hold Shift with the little finger of the other hand, then press the letter.",
       ["Amir and Sara. Dhaka and Delhi.", "On Friday we met Mr. Rahman.", "Every Child Can Learn To Type."], 14, 93, 30)
typing("ty10", 4, "Numbers", "Reach up from the home row and return. 1 to 5 are the left hand, 6 to 0 the right.",
       ["1 2 3 4 5 6 7 8 9 0", "12 pens, 34 books, 56 pages.", "The bus 78 leaves at 9 and 10."], 12, 93, 30)
typing("ty11", 5, "Whole sentences", "Keep a steady beat. Accuracy first, speed follows.",
       ["The quick brown fox jumps over the lazy dog.", "Pack my box with five dozen liquor jugs.", "Practice every day and your fingers will remember."], 18, 95, 35)
typing("ty12", 5, "Speed run", "The same rules, a higher mark. Sit straight and breathe.",
       ["How quickly daft jumping zebras vex.", "A good friend tells the truth, even when it is hard to hear.", "Small steps taken daily carry you farther than one big leap."], 25, 95, 40)

# A drill may not ask for keys that were not taught yet.
taught = set(" ")
for row in LESSONS:
    if row["app"] != "typing": continue
    taught |= {"ty1": set("fj"), "ty2": set("asdkl;"), "ty3": set("gh"), "ty4": set("ei"), "ty5": set("ruty"), "ty6": set("woqp"),
               "ty7": set("vmc,"), "ty8": set("zxbn."), "ty9": set("ABCDEFGHIJKLMNOPQRSTUVWXYZ"), "ty10": set("0123456789")}.get(row["id"], set())
    for card in row["cards"]:
        if card["type"] == "drill":
            missing = set(card["text"]) - taught
            assert not missing, (row["id"], card["text"], missing)

# curriculum > module (the level) > chapter > lessons
CHAPTERS = {"english": {1: "First words", 2: "Everyday sentences", 3: "Building blocks", 4: "Reading"},
            "arabic": {1: "The alphabet", 2: "Vowel marks", 3: "Words"},
            "typing": {1: "Home row", 2: "Top row", 3: "Bottom row", 4: "Capitals and numbers", 5: "Speed"}}
for row in LESSONS:
    row["chapter"] = CHAPTERS[row["app"]][row["level"]]
root = os.path.join(os.path.dirname(os.path.realpath(__file__)), "..", "apps")
for app in ("english", "arabic", "typing"):
    rows = [{k: v for k, v in r.items() if k != "app"} for r in LESSONS if r["app"] == app]
    with open(os.path.join(root, app, "lessons.json"), "w", encoding="utf-8") as f:
        json.dump(rows, f, ensure_ascii=False, indent=1)
        f.write("\n")
print(len(LESSONS), "lessons:", {a: sum(r["app"] == a for r in LESSONS) for a in ("english", "arabic", "typing")})
