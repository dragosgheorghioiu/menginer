# TODO ## DS
- should also 

## ECS should research the types of ECS:
### TYPES
1.archetype
    - performant
    - can be used to cache entities into archetypes arrays
    - archetypes should be a list of lists of entities with the required
      components to take part in that archetype
    - queries are used to check for changes between the archetypes should also
      be able to declare an entity as unchanging to be ignored by the querying
      that is running each frame
    - i should find a way to encode the archetypes in an efficient way

2.sparse arrays
    - fast add and remove entities and components
    - slow to query because it iterates through all the entities and checks
      every frame if it has the correct components
    - data is not really contiguos :(

3.bitset arrays
    - similar to sparse arrays
    - faster query because it just checks a bit set
    - still has to check every element on run

4.reactive arrays
    - similar to archetype but the list of entities for every system is queried
      for every change only
    - instead of 3d matrix of storing the data we have a 2d way
    - slow add remove components from entities (i think)

### IDEAS
i tend to think that archetypes are the best method in my case
another idea would be to separate the game specific entities and components
from engine specific ones

i think i should have some kind of tags for every type should also have some

### ARENAS
- add free list
kind of config file for the engine
