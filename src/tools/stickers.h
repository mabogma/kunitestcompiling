#pragma once
#include "OpenAITools.h"
#include "telegram/ITelegramClient.h"

namespace llmui {
AFuture<AString> listFavoriteStickers(ITelegramClient& telegram, IOpenAIChat& openAI);
}

namespace tools::stickers {
void rememberSticker(const td::td_api::sticker& sticker);

OpenAITools::Tool list(_<ITelegramClient> telegram, _<IOpenAIChat> openAI);
OpenAITools::Tool save(_<ITelegramClient> telegram);
OpenAITools::Tool send(_<ITelegramClient> telegram, _<td::td_api::chat> chat);
}
