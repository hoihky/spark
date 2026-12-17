
    template<typename Fn>
    void ForEach(Fn&& fn) {
        hostWorld.GetEntityGraph().ForEach(Forward<Fn>(fn));
    }

    template<typename Fn>
    void ForEach(Fn&& fn) const {
        hostWorld.GetEntityGraph().ForEach(Forward<Fn>(fn));
    }

    template<typename Fn>
    void ForEach(Fn&& fn, const GameObjectQueryFilter& filter) {
        hostWorld.GetEntityGraph().ForEach(Forward<Fn>(fn), filter);
    }

    template<typename Fn>
    void ForEach(Fn&& fn, const GameObjectQueryFilter& filter) const {
        hostWorld.GetEntityGraph().ForEach(Forward<Fn>(fn), filter);
    }

    template<typename Fn>
    void ForEachActive(Fn&& fn) {
        hostWorld.GetEntityGraph().ForEachActive(Forward<Fn>(fn));
    }

    template<typename Fn>
    void ForEachActive(Fn&& fn) const {
        hostWorld.GetEntityGraph().ForEachActive(Forward<Fn>(fn));
    }

    template<typename... ComponentTypes, typename Fn>
    void ForEachWithComponents(Fn&& fn, const GameObjectQueryFilter& filter = {}) {
        hostWorld.GetEntityGraph().ForEachWithComponents<ComponentTypes...>(Forward<Fn>(fn), filter);
    }

    template<typename... ComponentTypes, typename Fn>
    void ForEachWithComponents(Fn&& fn, const GameObjectQueryFilter& filter = {}) const {
        hostWorld.GetEntityGraph().ForEachWithComponents<ComponentTypes...>(Forward<Fn>(fn), filter);
    }

    template<typename T, typename Fn>
    void ForEachComponent(Fn&& fn, const GameObjectQueryFilter& filter = {}) {
        hostWorld.GetEntityGraph().ForEachComponent<T>(Forward<Fn>(fn), filter);
    }

    template<typename T, typename Fn>
    void ForEachComponent(Fn&& fn, const GameObjectQueryFilter& filter = {}) const {
        hostWorld.GetEntityGraph().ForEachComponent<T>(Forward<Fn>(fn), filter);
    }

    template<typename... ComponentTypes>
    [[nodiscard]] GameObject* FindFirstWithComponents(const GameObjectQueryFilter& filter = {}) {
        return hostWorld.GetEntityGraph().FindFirstWithComponents<ComponentTypes...>(filter);
    }

    template<typename... ComponentTypes>
    [[nodiscard]] GameObject* FindFirstWithComponents(const GameObjectQueryFilter& filter = {}) const {
        return hostWorld.GetEntityGraph().FindFirstWithComponents<ComponentTypes...>(filter);
    }

    /**
     * Archetype-style view: objects that have all <c>ComponentTypes</c>.
     * @code
     * world.Entities().View&lt;MeshComponent, MaterialComponent&gt;().Each(
     *     [](GameObject* o, MeshComponent& mesh, MaterialComponent& mat) { ... });
     * @endcode
     */
    template<typename... ComponentTypes>
    [[nodiscard]] EntityComponentView<ComponentTypes...> View(const GameObjectQueryFilter& filter = {}) {
        return EntityComponentView<ComponentTypes...>{hostWorld, filter};
    }

    template<typename... ComponentTypes>
    [[nodiscard]] EntityComponentView<ComponentTypes...> View(const GameObjectQueryFilter& filter = {}) const {
        return EntityComponentView<ComponentTypes...>{const_cast<GameWorld&>(hostWorld), filter};
    }
