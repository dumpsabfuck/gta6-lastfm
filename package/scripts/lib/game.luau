local Game = {}

-- Handles to people, cars and objects go stale when the game removes them.
function Game.exists(entity: any): boolean
    return type(entity) == "string" and vise.native.handle_valid(entity)
end

return Game
