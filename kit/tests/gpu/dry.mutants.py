[  # file, what stands there, the mistake, the test. Nothing here changes what the card is told, only when
    ('surfaces.cpp', 'if (dry.nothing(present_time())) { chain_old = true;', 'if (dry.nothing(present_time())) {', 'dry'),               # never made anew
    ('surfaces.cpp', 'now - since < 2000ull', 'now - since < 500ull', 'dry'),                                                      # a short rest is enough for it
    ('surfaces.cpp', 'dry.times == 2 && sync_apart', 'false', 'dry'),                                                              # the second queue stays
    ('surfaces.cpp', 'dry.times == 2 && sync_apart', 'dry.times == 1 && sync_apart', 'dry'),                                       # given up at the first time
    ('surfaces.cpp', 'since = now; times++; return true;', 'times++; return true;', 'dry'),                                        # a new one at every picture from then on
    ('surfaces.cpp', 'return; } dry.since = 0;', 'return; }', 'dry'),                                                              # short rests are added up
]
