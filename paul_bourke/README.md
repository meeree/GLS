# Paul Bourke L-system examples

GLS translations of the rule-based examples in [Paul Bourke’s L-System User Notes](https://paulbourke.org/fractals/lsys/), through the Von Koch snowflake. The introductory square-axiom example also appears later as **Koch Curve** and is included once.

Run from the GLS repo root.

```sh
./build/gls --render paul_bourke/koch_snowflake.gls 4
```

| Example | GLS file | Iterations |
| --- | --- | ---: |
| Koch curve | [koch_curve.gls](koch_curve.gls) | 2 |
| Introductory plant | [intro_plant.gls](intro_plant.gls) | 4 |
| Introductory square | [intro_square.gls](intro_square.gls) | 3 |
| Leaf | [leaf.gls](leaf.gls) | 7 |
| Bush A | [bush_a.gls](bush_a.gls) | 5 |
| Bush B | [bush_b.gls](bush_b.gls) | 3 |
| Bush C | [bush_c.gls](bush_c.gls) | 3 |
| Bush D (Saupe) | [bush_d.gls](bush_d.gls) | 6 |
| Bush E | [bush_e.gls](bush_e.gls) | 7 |
| Sticks | [sticks.gls](sticks.gls) | 5 |
| Algae A | [algae_a.gls](algae_a.gls) | 10 |
| Algae B | [algae_b.gls](algae_b.gls) | 13 |
| Weed | [weed.gls](weed.gls) | 6 |
| Triangle | [triangle.gls](triangle.gls) | 4 |
| Quadratic Gosper | [quadratic_gosper.gls](quadratic_gosper.gls) | 2 |
| Square Sierpinski | [square_sierpinski.gls](square_sierpinski.gls) | 4 |
| Crystal | [crystal.gls](crystal.gls) | 3 |
| Peano curve | [peano_curve.gls](peano_curve.gls) | 3 |
| Quadratic snowflake | [quadratic_snowflake.gls](quadratic_snowflake.gls) | 4 |
| Quadratic snowflake (Hasan Hosam) | [quadratic_snowflake_hosam.gls](quadratic_snowflake_hosam.gls) | 3 |
| Quadratic Koch island | [quadratic_koch_island.gls](quadratic_koch_island.gls) | 2 |
| Quadratic Koch island, second rule | [quadratic_koch_island_variant.gls](quadratic_koch_island_variant.gls) | 2 |
| Quadratic Koch island (Hasan Hosam) | [quadratic_koch_island_hosam.gls](quadratic_koch_island_hosam.gls) | 2 |
| Board | [board.gls](board.gls) | 3 |
| Hilbert curve | [hilbert.gls](hilbert.gls) | 5 |
| Sierpiński arrowhead | [sierpinski_arrowhead.gls](sierpinski_arrowhead.gls) | 6 |
| Von Koch snowflake | [koch_snowflake.gls](koch_snowflake.gls) | 4 |

The ports use the manual’s symbol table convention, with `+` turning left and `-` turning right. Bush E reuses the leaf’s length multiplier of 1.36 because its own entry gives no multiplier. The files cover the L-system rules. The article also shows separate IFS formulations and two bush images without accompanying rules.
