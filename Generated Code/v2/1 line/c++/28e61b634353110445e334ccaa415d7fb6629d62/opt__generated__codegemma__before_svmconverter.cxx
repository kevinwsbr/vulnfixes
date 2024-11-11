int ConvertMetaActions(const MetaActionSequence& rActions, OStream& rOStm) {
    int nCount = 0;

    for (const MetaAction* pAction : rActions) {
        switch (pAction->GetType()) {
            // Handle different action types here
            case MetaActionType::COLOR:
            // ...
            break;

            case MetaActionType::TEXTLINE:
            // ...
            break;

            // ...

            default:
                // Handle unknown action types
                break;
        }
    }

    return nCount;
}
