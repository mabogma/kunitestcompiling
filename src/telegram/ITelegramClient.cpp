#include "ITelegramClient.h"

// Both TDLib updates and query completions run on the client thread. An
// outgoing message may already be confirmed when its temporary id expires.
// Never publish a second result (including an error) to the same waiters.
template<typename TgObject, typename Query>
static AFuture<> loadCacheEntry(
    ITelegramClient& telegram, _<ITelegramClient::Cached<TgObject>> entry, Query query) {
    try {
        auto result = co_await telegram.sendQueryWithResult(std::invoke(std::move(query)));
        if (!entry->populated.hasResult()) {
            entry->tg = std::move(*result);
            entry->populated.supplyValue();
        }
    } catch (...) {
        if (!entry->populated.hasResult()) {
            entry->populated.supplyException(std::current_exception());
        }
    }
}

template<typename TgObject = td::td_api::chat>
static AFuture<_<TgObject>> genericCacheImpl(
    ITelegramClient& telegram,
    AMap<int64_t, _<ITelegramClient::Cached<TgObject>>>& cache,
    int64_t id,
    aui::factory<td::td_api::object_ptr<td::td_api::Function>> auto queryFunction) {
    if (auto v = cache.contains(id)) {
        auto entry = v->second;
        co_await entry->populated;
        co_return AUI_PTR_ALIAS(entry, tg);
    }
    auto dst = _new<ITelegramClient::Cached<TgObject>>();
    cache[id] = dst;
    // Keep the loader alive until either producer resolves the shared signal.
    // Its coroutine promise must be independent of that signal.
    auto loader = loadCacheEntry(telegram, dst, std::move(queryFunction));
    co_await dst->populated;

    co_return AUI_PTR_ALIAS(dst, tg);
}

AFuture<_<td::td_api::chat>> ITelegramClient::getChat(int64_t id) {
    return genericCacheImpl(*this, mChatCache, id, [=] {
        return td::td_api::make_object<td::td_api::getChat>(id);
    });
}

AFuture<_<td::td_api::user>> ITelegramClient::getUser(int64_t id) {
    return genericCacheImpl(*this, mUserCache, id, [=] {
        return td::td_api::make_object<td::td_api::getUser>(id);
    });
}

AFuture<_<td::td_api::message>> ITelegramClient::getMessage(int64_t chatId, int64_t messageId) {
    return genericCacheImpl(*this, mMessageCache[chatId], messageId, [=] {
        return td::td_api::make_object<td::td_api::getMessage>(chatId, messageId);
    });
}

