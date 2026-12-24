// アイコンがクリックされたときに実行されるイベント
chrome.action.onClicked.addListener(() => {
    // index.html を新しいタブで開く
    chrome.tabs.create({ url: 'index.html' });
});