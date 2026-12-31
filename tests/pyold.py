"""Starts the Python rules service with the day's two random quest picks set to the C++ ones."""
import os, random, sys
sys.path.insert(0, sys.argv[1] + "/feather")
import daemon, game
class Picks(random.Random):
    def sample(self, pool, k):
        return os.environ["PICKS"].split(",") if os.environ.get("PICKS") else super().sample(pool, k)
def make(seed=None):
    return Picks(seed)
game.random = type("R", (), {"Random": make, "SystemRandom": random.SystemRandom})
daemon.SHELL_PATH = daemon.SHELL_PATH
game.Game.today_count = lambda self, key, n=1: None   # quests are a board of their own now; neither side pays them
sys.argv = sys.argv[1:]
sys.exit(daemon.main())
