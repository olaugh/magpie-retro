# Macondo 0.2.10 to 1.1.0 (César Del Solar and later authors)
GPL-3.0. `BUGS.md` lists the faults by version, the tests and the matches. The files of a release are never changed: only a directory `cmd/line` of ours is added in `work/macondo-VERSION/`.

## Building
`bash build.sh VERSION` takes the release out of `original/macondo/macondo.git` and builds `work/bin/macondo_line-VERSION` (for 1.x the Zig engine `work/bin/macondo-zig-VERSION` and our `siu_line`, which speaks its SIU protocol). `OUT=+race bash build.sh VERSION -race` makes the thread-checked build. `bash lexicon.sh TWL98 WORDS` makes the word graphs: to 0.5.0 with each version's own `cmd/make_gaddag`; for 0.6 on (.kwg, for which most releases had no maker) with the engine of 1.1.0. All give the 167,964 words of our list.
`work/bin/macondo_line-V work/macondo-V/data TWL98 static|endgame|sim [THREADS [SECONDS]]` speaks the line protocol of `crab_line.c`; also `*POSITION` all plays with their values, `=POSITION` play and value, `#POSITION` the same with a checksum of all plays, `!SEED` a game moved by the program's own game.
In `automation/referee/players.py`: `macondo-VERSION` (static), `-endgame`, `-sim`; `MTHREADS` (1) and `MSECONDS` (5) a turn. No version fetches anything at run time: 0.14.0's update address is set to an unused port of this machine.

## Versions, and why
| version | commit, date | the last before, or first with |
|---|---|---|
| 0.2.10 | dedef53f, 2019-07-18 | the last with values of single tiles and pairs; static only |
| 0.2.11 | 84167317, 2020-02-23 | the first with a value for every leave, and the first endgame solver |
| 0.4.4 | 8be02df4, 2020-05-24 | the first Monte Carlo simulation in a final release; 261 engine commits before the next |
| 0.4.8 | 380f9c32, 2022-06-09 | before the endgame changes of 0.4.10 (hash table, passes) |
| 0.4.13 | 38fe2f34, 2023-01-28 | the last without the computer player `ai/bot`; simulation ranks by win chance |
| 0.5.0 | 5906fc01, 2023-03-08 | the first simulating computer player and inference; the last with .gaddag files |
| 0.6.1 | 9b5ca298, 2023-03-19 | the new word graph, with its two faults of play (MC1, MC2) |
| 0.6.8 | a33a705e, 2023-05-18 | the last alpha-beta endgame |
| 0.8.5 | 43c1359c, 2023-08-23 | the new endgame and the pre-endgame solver, before the crash of MC3 was mended |
| 0.8.10 | db4d957d, 2024-01-17 | before the pre-endgame changes of 0.9.0 (MC10) |
| 0.10.1 | 6cee6b27, 2024-11-24 | before the changes of inference (0.10.2), of the order of simulated plays (0.10.7) and of the pre-endgame's crash (MC27, 0.10.8) |
| 0.11.5 | 974630d6, 2025-11-25 | before the endgame change of 0.11.6 |
| 0.12.3 | 405b6ebf, 2026-03-31 | the last without word maps |
| 0.13.1 | 08440287, 2026-04-29 | the first with word maps, with their crash (MC4) |
| 0.14.0 | 38d54a20, 2026-11-18 | the last engine in Go |
| 1.1.0 | 0233f982, 2026-12-25 | the engine in Zig |

0.6.4 is built as a check on MC1 and MC2 only. Before 0.2.0 there is no computer player. Every version tried could be built, all with the Go already here (1.26.3).

## Players
- static: the best play by value. 1.1.0: `go gen top 1`.
- endgame: static until the bag is empty, then the solver. 0.2.11-0.4.13: the command of the shell, 4 plies, no limit of time. 0.5.0 on: the computer player HASTY_PLUS_ENDGAME_BOT with SECONDS a turn; from 0.8.5 it also solves with one tile in the bag. 1.1.0: static with tiles in the bag, `go auto movetime` without, so its pre-endgame solver plays only in -sim.
- **The sim players are not Woogles' BestBot.** From 0.5.0 to 0.14.0 our glue (`line/glue-bot.go.in`) does not set `MinSimPlies`, so they start from 2 plies; BestBot is set to 5 (`cmd/lambda/main.go:79` in 0.14.0). See WOOGLES-BOTS.md.
- sim: 0.4.4-0.4.13: the shell's "gen 15", "sim 2", stopped after SECONDS (best by value to 0.4.8, by win chance in 0.4.13). 0.5.0 on: SIMMING_BOT. 1.1.0: `go auto movetime`.
- Inference is not entered: it needs the opponent's last move, which the line protocol does not carry.

## Data used
- Values of leaves: no version has any for TWL98. 0.2.10: `NWL18/leave_values_011019_v5.csv`; 0.2.11: NWL18's, asked for by that name (with "TWL98" the released program stops on a nil pointer); 0.4.4-0.6.8 and 0.8.5: the `default_english` they fall back to; 0.8.10: NWL20; 0.10.1-0.13.1: NWL23 (a newer table from 0.11.5). 0.14.0 and 1.1.0 are sent out without values and would fetch them; they are given the last NWL23 table in the repository (0.13.3, SHA-256 37dea945c29c3773eb4cd5a4117f3d3256c8b548cd3bf3b5ce8a219cb5e0a3fa). So these two are not wholly "as sent out".
- Pre-endgame table: empty in all Go versions; fitted in 1.1.0.
- Memory: 0.8.5 takes a quarter of the machine's memory for its table with no way to say less, so its build is told that the machine has 4 GB (`line/totalmem.go`). From 0.8.10 our front end sets the fraction to 0.02.

## Downloads (25 December 2026, approved by John)
- Zig 0.17.1 for macOS arm64, `https://ziglang.org/download/0.17.1/zig-aarch64-macos-0.17.1.tar.xz`, 54,001,240 bytes, SHA-256 75f1bc7a1e9852f17ec9a0c1895f767c4ec56d46bc8a834920eece1d0359dd8d as published. The signature was not checked: minisign is not here. Unpacked in `work/zig`, not installed. Zig itself needs no packages.
- Go modules, from proxy.golang.org into `work/gomod`: 166 archives, 321545786 bytes (321,636,328 with their small files). Checksum checking was on (`work/env.sh`); every archive's hash equals the one in the go.sum of a release compiled here. Some belong only to releases compiled in passing (0.8.7, 0.10.8, 0.11.8).
- Together 375.6 MB.

Module, version, bytes, hash:
```
github.com/aead/chacha20 v0.0.0-20180709150244-8b13a72661da 28803 h1:KjTM2ks9d14ZYCvmHS9iAKVt9AyzRSqNU1qabPih5BY=
github.com/alecthomas/mph v0.0.0-20190930022807-712982e3d8a2 9244 h1:3QU1afrYIAZZo5tf7/O7DAOUNn05wlxHZoB9YSXVg08=
github.com/apache/arrow/go/arrow v0.0.0-20211112161151-bc219186db40 647436 h1:q4dksr6ICHXqG5hm0ZW5IHyeEJXoIJSOZeBLmWPNeIQ=
github.com/awalterschulze/gographviz v0.0.0-20190522210029-fa59802746ab 196145 h1:+cdNqtOJWjvepyhxy23G7z7vmpYCoC65AP0nqi1f53s=
github.com/awalterschulze/gographviz v2.0.3+incompatible 195073 h1:9sVEXJBJLwGX7EQVhLm2elIKCm7P2YHFC8v6096G09E=
github.com/chewxy/hm v1.0.0 30526 h1:zy/TSv3LV2nD3dwUEQL2VhXeoXbb9QkpmdRAVUFiA6k=
github.com/chewxy/math32 v1.0.4 48204 h1:dfqy3+BbCmet2zCkaDaIQv9fpMxnmYYlAEV2Iqe3DZo=
github.com/chewxy/math32 v1.10.1 60441 h1:LFpeY0SLJXeaiej/eIp2L40VYfscTvKh/FSEZ68uMkU=
github.com/chewxy/math32 v1.11.1 69098 h1:b7PGHlp8KjylDoU8RrcEsRuGZhJuz8haxnKfuMMRqy8=
github.com/domino14/word-golib v0.1.9 42141 h1:2o5IiSal6N9903oR2WSDttsBKig8Jfvtwh1VTC0eJrk=
github.com/domino14/word-golib v0.2.15 43377 h1:/Ema1vgmB8hBbTh848iQF5aHB5UmqeYZ2GxJEhc9oXc=
github.com/domino14/word-golib v0.2.18 43911 h1:kyKcjFwluwk8ERA5nJs0mK86bVjhTacuhDDm7X60dzU=
github.com/domino14/word-golib v0.2.19 43911 h1:LFUeTdufNNbPMx/GqNbTVE2exfCOX+0wtppmfderraA=
github.com/domino14/word-golib v0.2.2 41922 h1:KNqYjhErNDnCR7n4OJJoKTiN5zSrgWSf1Qbb/byV9fg=
github.com/domino14/word-golib v0.2.22 44688 h1:la67AdO8DMrpSemXVGU+XvlY5B0qlrSft7YeCgi8pMc=
github.com/domino14/word-golib v0.2.3 41970 h1:ZujAaU7fBzcQFupow6WmLHJv5qSmyZ8JuTOn5Hkpaec=
github.com/domino14/word-golib v0.3.0 49313 h1:SN/kO141U8/jnSxFUTQgrZuQJ9CXgO2uO2cbxeZ6Dgg=
github.com/fsnotify/fsnotify v1.10.1 120092 h1:b0/UzAf9yR5rhf3RPm9gf3ehBPpf0oZKIjtpKrx59Ho=
github.com/fsnotify/fsnotify v1.7.0 90661 h1:8JEhPFa5W2WU7YfeZzPNqzMP6Lwt7L2715Ggo0nosvA=
github.com/fsnotify/fsnotify v1.9.0 116946 h1:2Ml+OJNzbYCTzsxtv8vKSFD9PbJjmhYF14k/jKC7S9k=
github.com/go-viper/mapstructure/v2 v2.2.1 49964 h1:ZAaOCxANMuZx5RCeg0mBdEZk7DZasvvZIxtHqx8aGss=
github.com/go-viper/mapstructure/v2 v2.4.0 61781 h1:EBsztssimR/CONLSZZ04E8qAkxNYq4Qp9LvH92wZUgs=
github.com/go-viper/mapstructure/v2 v2.5.0 67553 h1:vM5IJoUAy3d7zRSVtIwQgBj7BiWtMPfmPEgAXnvj1Ro=
github.com/gogo/protobuf v1.3.2 2700673 h1:Ov1cvc58UF3b5XjBnZv7+opcTcQFZebYjWzi34vdm4Q=
github.com/golang/protobuf v1.4.0 205991 h1:oOuy+ugB+P/kBdUnG5QaMXSIyJ1q38wWSojYCb3z5VQ=
github.com/golang/protobuf v1.5.4 208060 h1:i7eJL8qZTpSEXOPTxNKhASYpMn+8e5Q6AdndVa1dWek=
github.com/google/flatbuffers v1.11.0 1180341 h1:O7CEyB8Cb3/DmtxODGtLHcEvpr81Jm5qLg/hsHnxA2A=
github.com/google/flatbuffers v2.0.6+incompatible 2412947 h1:XHFReMv7nFFusa+CEokzWbzaYocKXI6C7hdU5Kgh9Lw=
github.com/google/flatbuffers v25.12.19+incompatible 3393909 h1:haMV2JRRJCe1998HeW/p0X9UaMTK6SDo0ffLn2+DbLs=
github.com/google/uuid v1.1.1 21279 h1:Gkbcsh/GbpXz7lPftLA3P6TYMwjCLYm83jiFQZF/3gY=
github.com/google/uuid v1.3.0 25027 h1:t6JiXgmwXMjEs8VusXIJk2BXHsn+wx8BZdTaoZ5fu7I=
github.com/hashicorp/hcl v1.0.0 121655 h1:0Anlzjpi4vEasTeNFn2mLJgTSwt0+6sfsiTG8qcWGx4=
github.com/leesper/go_rng v0.0.0-20190531154944-a612b043e353 23009 h1:X/79QL0b4YJVO5+OsPH9rF2u428CIrGL/jLmPsoOQQ4=
github.com/lithammer/shortuuid v3.0.0+incompatible 13382 h1:NcD0xWW/MZYXEHa6ITy6kaXN5nwm/V115vj2YXfhS0w=
github.com/magiconair/properties v1.8.7 41649 h1:IeQXZAiQcpL9mgcAe1Nu6cX9LLw6ExEHKjN0VQdvPDY=
github.com/mattn/go-colorable v0.1.13 13909 h1:fFA4WZxdEF4tXPZVKMLwD8oUnCTTo08duU7wxecdEvA=
github.com/mattn/go-colorable v0.1.14 13436 h1:9A9LHSqF/7dyVVX6g0U9cwm9pG3kP9gSzcuIPHPsaIE=
github.com/mattn/go-colorable v0.1.15 13989 h1:+u9SLTRGnXv73cEsnsmoZBom+dMU88B2M0aDcWy0/jY=
github.com/mattn/go-isatty v0.0.17 8935 h1:BTarxUcIeDqL27Mc+vyvdWYSL28zpIhv3RoTdsLMPng=
github.com/mattn/go-isatty v0.0.20 8936 h1:xfD0iDuEKnDkl03q4limB+vH+GxLEtL/jb4xVJSWWEY=
github.com/mattn/go-isatty v0.0.24 9195 h1:tGZZoVgT/KiqK1c8ocVLeDS8BSWMRd47J3Lbz7vsReI=
github.com/mitchellh/mapstructure v1.5.0 35272 h1:jeMsZIYE/09sWLaz43PL7Gy6RuMjD2eJVyuac5Z2hdY=
github.com/namsral/flag v1.7.4-pre 17959 h1:b2ScHhoCUkbsq0d2C15Mv+VU8bl8hAXV8arnWiOHNZs=
github.com/owulveryck/onnx-go v0.5.0 9216895 h1:dnSKdTVs8gCbI3MUu91J74YjnYQTDEjoQluN0+/brSg=
github.com/pbnjay/memory v0.0.0-20210728143218-7b4eea64cf58 6805 h1:onHthvaw9LFnH4t2DcNVpwGmV9E1BkGknEliJkfwQj0=
github.com/pelletier/go-toml/v2 v2.1.1 937702 h1:LWAJwfNvjQZCFIDKWYQaM62NcYeYViCmWIwmOStowAI=
github.com/pelletier/go-toml/v2 v2.2.3 940351 h1:YmeHyLY8mFWbdkNWwpr+qIL2bEqT0o95WSdkNHvL12M=
github.com/pelletier/go-toml/v2 v2.2.4 942178 h1:mye9XuhQ6gvn5h28+VilKrrPoQVanw5PMw/TB0t5Ec4=
github.com/pelletier/go-toml/v2 v2.3.0 959480 h1:k59bC/lIZREW0/iVaQR8nDHxVq8OVlIzYCOJf421CaM=
github.com/pelletier/go-toml/v2 v2.4.3 1025455 h1:GTRvJQutkOSftxIFD5xw9aepkYNuPWmVJpffdDPYVpY=
github.com/pkg/errors v0.9.1 17866 h1:FEBLx1zS214owpjy7qsBeixbURkuhQAwrK5UwLGTwt4=
github.com/rs/zerolog v1.14.3 238763 h1:4EGfSkR2hJDB0s3oFfrlPqjU1e4WLncergLil3nEKW0=
github.com/rs/zerolog v1.18.0 242031 h1:CbAm3kP2Tptby1i9sYy2MGRg0uxIN9cyDb59Ys7W8z8=
github.com/rs/zerolog v1.19.0 245589 h1:hYz4ZVdUgjXTBUmrkrw55j1nHx68LfOKIQk5IYtyScg=
github.com/rs/zerolog v1.29.0 191729 h1:Zes4hju04hjbvkVkOhdl2HpZa+0PmVwigmo8XoORE5w=
github.com/rs/zerolog v1.31.0 194978 h1:FcTR3NnLWW+NnTwwhFWiJSZr4ECLpqCm6QsEnyvbV4A=
github.com/rs/zerolog v1.33.0 240553 h1:1cU2KZkvPxNyfgEmhHAz/1A9Bz+llsdYzklWFzgp0r8=
github.com/rs/zerolog v1.34.0 242512 h1:k43nTLIwcTVQAncfCw4KZ2VY6ukYoZaBPNOE8txlOeY=
github.com/rs/zerolog v1.35.0 281987 h1:VD0ykx7HMiMJytqINBsKcbLS+BJ4WYjz+05us+LRTdI=
github.com/rs/zerolog v1.35.1 282257 h1:m7xQeoiLIiV0BCEY4Hs+j2NG4Gp2o2KPKmhnnLiazKI=
github.com/sagikazarmark/locafero v0.11.0 15848 h1:1iurJgmM9G3PA/I+wWYIOw/5SyBtxapeHDcg+AAIFXc=
github.com/sagikazarmark/locafero v0.12.0 15337 h1:/NQhBAkUb4+fH1jivKHWusDYFjMOOKU88eegjfxfHb4=
github.com/sagikazarmark/locafero v0.9.0 16634 h1:GbgQGNtTrEmddYDSAH9QLRyfAHY12md+8YFTqyMTC9k=
github.com/sagikazarmark/slog-shim v0.1.0 23211 h1:diDBnUNK9N/354PgrxMywXnAwEr1QZcOr6gto+ugjYE=
github.com/samber/lo v1.37.0 47687 h1:XjVcB8g6tgUp8rsPsJ2CvhClfImrpL04YpQHXeHPhRw=
github.com/samber/lo v1.38.1 48818 h1:j2XEAqXKb09Am4ebOg31SpvzUTTs6EN3VfgeLUhPdXM=
github.com/samber/lo v1.39.0 48917 h1:4gTz1wUhNYLhFSKl6O+8peW0v2F4BCY034GRpU9WnuA=
github.com/samber/lo v1.47.0 58983 h1:z7RynLwP5nbyRscyvcD043DWYoOcYRv3mV8lBeqOCLc=
github.com/samber/lo v1.50.0 66934 h1:XrG0xOeHs+4FQ8gJR97zDz5uOFMW7OwFWiFVzqopKgY=
github.com/samber/lo v1.53.0 126677 h1:t975lj2py4kJPQ6haz1QMgtId2gtmfktACxIXArw3HM=
github.com/sourcegraph/conc v0.3.0 38489 h1:OQTbbt6P72L20UqAkXXuLOj79LfEanQ+YQFNpLA9ySo=
github.com/sourcegraph/conc v0.3.1-0.20240121214520-5f936abd7ae8 43935 h1:+jumHNA0Wrelhe64i8F6HNlS8pkoyMv5sreGx2Ry5Rw=
github.com/spf13/afero v1.11.0 122472 h1:WJQKhtpdm3v2IzqG8VMqrr6Rf3UYpEF239Jy9wNepM8=
github.com/spf13/afero v1.14.0 87928 h1:9tH6MapGnn/j0eb0yIXiLjERO8RB6xIVZRDCX7PtqWA=
github.com/spf13/afero v1.15.0 90220 h1:b/YBCLWAJdFWJTN9cLhiXXcD7mzKn9Dm86dNnfyQw1I=
github.com/spf13/cast v1.10.0 34484 h1:h2x0u2shc1QuLHfxi+cTJvs30+ZAHOGRic8uyGTDWxY=
github.com/spf13/cast v1.6.0 18029 h1:GEiTHELF+vaR5dhz3VqZfFSzZjYbgeKDpBxQVS4GYJ0=
github.com/spf13/cast v1.7.0 18084 h1:ntdiHjuueXFgm5nzDRdOS4yfT43P5Fnud6DH50rz/7w=
github.com/spf13/cast v1.8.0 20418 h1:gEN9K4b8Xws4EX0+a0reLmhq8moKn7ntRlQYgjPeCDk=
github.com/spf13/pflag v1.0.10 108741 h1:4EBh2KAYBwaONj6b2Ye1GiHfwjqyROoF4RwYO+vPwFk=
github.com/spf13/pflag v1.0.5 88931 h1:iy+VFUOCP1a+8yFto/drg2CJ5u0yRoB7fZw3DKv/JXA=
github.com/spf13/pflag v1.0.6 94062 h1:jFzHGLGAlb3ruxLB8MhbI6A8+AQX/2eW4qeyNZXNp2o=
github.com/spf13/viper v1.18.2 142512 h1:LUXCnvUvSM6FXAsj6nnfc8Q2tp1dIgUfY9Kc8GsSOiQ=
github.com/spf13/viper v1.19.0 143899 h1:RWq5SEjt8o25SROyN3z2OrDB9l7RPd3lwTWU8EcEdcI=
github.com/spf13/viper v1.20.1 119681 h1:ZMi+z/lvLyPSCoNtFCpqjy0S4kPbirhpTMwl8BkW9X4=
github.com/spf13/viper v1.21.0 119764 h1:x5S+0EU27Lbphp4UKm1C+1oQO+rKx36vfCoaVebLFSU=
github.com/subosito/gotenv v1.6.0 17070 h1:9NlTDc1FTs4qu0DDq7AEtTPNw6SVm7uBMsUCUjABIf8=
github.com/xtgo/set v1.0.0 18390 h1:6BCNBRv3ORNDQ7fyoJXRv+tstJz3m1JVFQErfeZz2pY=
github.com/yalue/onnxruntime_go v1.36.0 29890665 h1:iH1Q++DcsyT9sWtN26KYimESlI5hhXpKaChHDS44oV4=
go.yaml.in/yaml/v3 v3.0.4 106476 h1:tfq32ie2Jv2UxXFdLJdh3jXuOzWiL1fo0bu/FbuKpbc=
go.yaml.in/yaml/v3 v3.0.5 107640 h1:N6y/pJk8buWs9NY5ERU2HSMfm+IuD/OtfdAnq6kESPw=
go4.org/unsafe/assume-no-moving-gc v0.0.0-20231121144256-b99613f794b6 4372 h1:lGdhQUN/cnWdSH3291CUuxSEqc+AsGTiDxPP3r2J0l4=
golang.org/x/exp v0.0.0-20230307190834-24139beb5833 442115 h1:SChBja7BCQewoTAU7IgvucQKMIXrEpFxNMs0spT3/5s=
golang.org/x/exp v0.0.0-20230321023759-10a507213a29 441974 h1:ooxPy7fPvB4kwsA2h+iBNHkAbp/4JxTSwCmvdjEYmug=
golang.org/x/exp v0.0.0-20231110203233-9a3e6036ecaa 463712 h1:FRnLl4eNAQl8hwxVVC17teOw8kdjVDVAiFMtgUdTSRQ=
golang.org/x/exp v0.0.0-20240103183307-be819d1f06fc 589706 h1:ao2WRsKSzW6KuUY9IWPwWahcHCgR0s52IfwutMfEbdM=
golang.org/x/net v0.43.0 1910619 h1:lat02VYK2j4aLzMzecihNvTlJNQUq316m2Mr9rnM6YE=
golang.org/x/net v0.51.0 1952840 h1:94R/GTO7mt3/4wIKpcR5gkGmRLOuE/2hNGeWq/GBIFo=
golang.org/x/net v0.52.0 1959411 h1:He/TN1l0e4mmR3QqHMT2Xab3Aj3L9qjbhRm78/6jrW0=
golang.org/x/net v0.57.0 1870963 h1:K5+3DljvIuDG9/Jv9rvyMywYNFCQ9RSUY6OOTTkT+tE=
golang.org/x/sync v0.0.0-20200317015054-43a5402ce75a 27020 h1:WXEvlFVvvGxCJLG6REjsT03iWnKLEWinaScsxF2Vm2o=
golang.org/x/sync v0.0.0-20200625203802-6e8e738ad208 27028 h1:qwRHBd0NqMbJxfbotnDhm2ByMI1Shq4Y6oRJo21SGJA=
golang.org/x/sync v0.1.0 27781 h1:wsuoTGHzEhffawBOhz5CYhcrV4IdKZbEyZjBMuTp12o=
golang.org/x/sync v0.14.0 26395 h1:woo0S4Yywslg6hp4eUFjTVOyKt0RookbpAHG4c1HmhQ=
golang.org/x/sync v0.16.0 25707 h1:ycBJEhp9p4vXvUZNszeOq0kGTPghopOL8q0fq3vstxw=
golang.org/x/sync v0.20.0 25681 h1:e0PTpb7pjO8GAtTs2dQ6jYa5BWYlMuX047Dco/pItO4=
golang.org/x/sync v0.22.0 25790 h1:SZjpbeLmrCk4xhRSZFNZW5gFUeCeFgjekvI/+gfScek=
golang.org/x/sync v0.5.0 26308 h1:60k92dhOjHxJkrqnwsfl8KuaHbn/5dl0lUPUklKo3qE=
golang.org/x/sync v0.8.0 26973 h1:3NFvSEYkUoMifnESzZl15y791HH1qU2xm6eCJU5ZPXQ=
golang.org/x/sys v0.14.0 1900122 h1:Vz7Qs629MkJkGyHxUlRHizWJRG2j8fbQKjELVSNhy7Q=
golang.org/x/sys v0.15.0 1901954 h1:h48lPFYpsTvQJZF4EKyI4aLHaev3CxivZmv7yZig9pc=
golang.org/x/sys v0.25.0 1967714 h1:r+8e+loiHxRqhXVl6ML1nO3l1+oFoWbnlu2Ehimmi34=
golang.org/x/sys v0.33.0 1994091 h1:q3i8TbbEz+JRD9ywIRlyRAQbM0qF7hu24q3teo2hbuw=
golang.org/x/sys v0.35.0 1998204 h1:vz1N37gP5bs89s7He8XuIYXpyY0+QlsKmzipCbUtyxI=
golang.org/x/sys v0.42.0 2009900 h1:omrd2nAlyT5ESRdCLYdm3+fMfNFE/+Rf4bDIQImRJeo=
golang.org/x/sys v0.47.0 2022425 h1:o7XGOvZQCADBQQ4Y7VNq2dRWQR7JmOUW8Kxx4ZsNgWs=
golang.org/x/sys v0.6.0 1892073 h1:MVltZSvRTcU2ljQOhs94SXPftV6DCNnZViHeQps87pQ=
golang.org/x/text v0.14.0 9235236 h1:ScX5w1eTa3QqT8oi6+ziP7dTV1S2+ALU0bI+0zXKWiQ=
golang.org/x/text v0.18.0 9235290 h1:XvMDiNzPAl0jr17s6W9lcaIhGUfUORdGCNsuLmPG224=
golang.org/x/text v0.25.0 9234171 h1:qVyWApTSYLk/drJRO5mDlNYskwQznZmkpV2c8q9zls4=
golang.org/x/text v0.28.0 9234223 h1:rhazDwis8INMIwQ4tpjLDzUhx6RlXqZNPEM0huQojng=
golang.org/x/text v0.35.0 7015058 h1:JOVx6vVDFokkpaq1AEptVzLTpDe9KGpj5tR4/X+ybL8=
golang.org/x/text v0.40.0 7015236 h1:Ub2Z6/xjgF1WrYQz2nuITOEegKFtiIy+rieRJ5lHZKs=
golang.org/x/xerrors v0.0.0-20200804184101-5ec99f83aff1 22295 h1:go1bK/D/BFZV2I8cIQd1NKEZ+0owSTG1fDTci4IqFcE=
golang.org/x/xerrors v0.0.0-20240903120638-7835f813f4da 21783 h1:noIWHXmPHxILtqtCOPIhSt0ABwskkZKjD3bXGnZGpNY=
gonum.org/v1/gonum v0.13.0 4609831 h1:a0T3bh+7fhRyqeNbiC3qVHYmkiQgit3wnNan/2c0HMM=
gonum.org/v1/gonum v0.14.0 4616907 h1:2NiG67LD1tEH0D7kM+ps2V+fXmsAnpUeec7n8tcr4S0=
gonum.org/v1/gonum v0.15.1 4646175 h1:FNy7N6OUZVUaWG9pTiD+jlhdQ3lMP+/LcTpJ6+a8sQ0=
gonum.org/v1/gonum v0.16.0 4643461 h1:5+ul4Swaf3ESvrOnidPp4GZbzf0mxVQpDCYUQE7OJfk=
gonum.org/v1/gonum v0.17.0 4678507 h1:VbpOemQlsSMrYmn7T2OUvQ4dqxQXU+ouZFQsZOx50z4=
google.golang.org/genproto/googleapis/rpc v0.0.0-20250707201910-8d1bb00bc6a7 39821 h1:pFyd6EwwL2TqFf8emdthzeX+gZE1ElRq3iM8pui4KBY=
google.golang.org/genproto/googleapis/rpc v0.0.0-20250825161204-c5933d9347a5 39823 h1:eaY8u2EuxbRv7c3NiGK0/NedzVsCcV6hDuU5qPX5EGE=
google.golang.org/genproto/googleapis/rpc v0.0.0-20260120221211-b8f7ae30c516 39793 h1:sNrWoksmOyF5bvJUcnmbeAmQi8baNhqg5IWaI3llQqU=
google.golang.org/genproto/googleapis/rpc v0.0.0-20260319201613-d00831a3d3e7 39793 h1:ndE4FoJqsIceKP2oYSnUZqhTdYufCYYkqwtFzfrhI7w=
google.golang.org/genproto/googleapis/rpc v0.0.0-20260807164820-c8921c73eeea 40888 h1:kVhQEPTpKQahD5+JSBTfBB19wcgQTTjAIn45MBqnyHk=
google.golang.org/grpc v1.75.0 2707168 h1:+TW+dqTd2Biwe6KKfhE5JpiYIBWq865PhKGSXiivqt4=
google.golang.org/grpc v1.79.3 2779269 h1:sybAEdRIEtvcD68Gx7dmnwjZKlyfuc61Dyo9pGXXkKE=
google.golang.org/grpc v1.80.0 2793421 h1:Xr6m2WmWZLETvUNvIUmeD5OAagMw3FiKmMlTdViWsHM=
google.golang.org/grpc v1.83.0 2994786 h1:JeNZEKJFbQxArAMl+hiytHauacDNqJUllNfmIMmpqnQ=
google.golang.org/protobuf v1.21.0 1456574 h1:qdOKuR/EIArgaWNjetjgTzgVTAZ+S/WXVrq9HW9zimw=
google.golang.org/protobuf v1.25.0 1543881 h1:Ejskq+SyPohKW+1uil0JJMtmHCgJPJ/qWTxr8qp+R4c=
google.golang.org/protobuf v1.29.0 1598386 h1:44S3JjaKmLEE4YIkjzexaP+NzZsudE3Zin5Njn/pYX0=
google.golang.org/protobuf v1.29.1 1598421 h1:7QBf+IK2gx70Ap/hDsOmam3GE0v9HicjfEdAxE62UoM=
google.golang.org/protobuf v1.31.0 1613098 h1:g0LDEJHgrBl9N9r17Ru3sqWhkIx2NB67okBHPwC7hs8=
google.golang.org/protobuf v1.32.0 1627267 h1:pPC6BG5ex8PDFnkbrGU3EixyhKcQ2aDuBS36lqK/C7I=
google.golang.org/protobuf v1.34.2 1867657 h1:6xV6lTsCfpGD21XK49h7MhtcApnLqkfYgPcdHftf6hg=
google.golang.org/protobuf v1.36.11 2273786 h1:fV6ZwhNocDyBLK0dj+fg8ektcVegBBuEolpbTQyBNVE=
google.golang.org/protobuf v1.36.12 2354385 h1:pJOKDDOyeXErUroCihFAd5LQuwXBSpVnKGrj5o/fwxc=
google.golang.org/protobuf v1.36.6 2239723 h1:z1NpPI8ku2WgiWnf+t9wTPsn6eP1L7ksHUlkfLvd9xY=
google.golang.org/protobuf v1.36.8 2245481 h1:xHScyCOEuuwZEc6UtSOvPbAT4zRh0xcNRYekJwfqyMc=
gopkg.in/ini.v1 v1.67.0 71817 h1:Dgnx+6+nfE+IfzjUEISNeydPJh9AXNNsWbGP9KzCsOA=
gopkg.in/yaml.v2 v2.2.8 80666 h1:obN1ZagJSUGI0Ek/LBmuj4SNLPfIny3KsKFopxRdj10=
gopkg.in/yaml.v2 v2.3.0 80765 h1:clyUAQHOM3G0M3f5vQj7LuJrETvjVot3Z5el9nffUtU=
gopkg.in/yaml.v2 v2.4.0 81183 h1:D8xgwECY7CYvx+Y2n4sBz93Jn9JRvxdiyyo8CTfuKaY=
gopkg.in/yaml.v3 v3.0.1 104623 h1:fxVm/GzAzEWqLHuvctI91KS9hhNmmWOoWu0XTYJS7CA=
gorgonia.org/dawson v1.1.0 3581 h1:o7+eJ3SKi9sheH19lpOat//tDbg0Y+M9iY/lH79VHqY=
gorgonia.org/dawson v1.2.0 3581 h1:hJ/aofhfkReSnJdSMDzypRZ/oWDL1TmeYOauBnXKdFw=
gorgonia.org/gorgonia v0.9.18 83872358 h1:LlEhqMjPwyKlLdy3iuWHI2k1znxormNedKayQaLgbm0=
gorgonia.org/gorgonia v0.9.4 43879406 h1:msE583U+EuthijznpLPJ1Uk6LbNqZCWX/5mgq/L/EGg=
gorgonia.org/tensor v0.9.24 470224 h1:8ahrfwO4iby+1ILObIqfjJa+wyA2RoCfJSS3LVERSRE=
gorgonia.org/tensor v0.9.3 422872 h1:lNbhJqiPaEdBoPyj6I6uhhWQKMBtLQXUOX+gxL5JBWc=
gorgonia.org/vecf32 v0.9.0 28748 h1:PClazic1r+JVJ1dEzRXgeiVl4g1/Hf/w+wUSqnco1Xg=
gorgonia.org/vecf64 v0.9.0 33023 h1:bgZDP5x0OzBF64PjMGC3EvTdOoMEcmfAh1VCUnZFm1A=
lukechampine.com/frand v1.4.1 10602 h1:L4l4KVKu0kRfAEiz/b9/xQbc4bycSD+UFjzh4E8q7lE=
lukechampine.com/frand v1.4.2 10603 h1:RzFIpOvkMXuPMBb9maa4ND4wjBn71E1Jpf8BzJHMaVw=
lukechampine.com/frand v1.5.1 8442 h1:fg0eRtdmGFIxhP5zQJzM1lFDbD6CUfu/f+7WgAZd5/w=
```
