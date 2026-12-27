(function () {
    const searchInput = document.getElementById("library-search");
    const clearBtn = document.getElementById("library-search-clear");
    const statusEl = document.getElementById("library-search-status");
    const tocEl = document.getElementById("library-toc");
    const listEl = document.getElementById("library-list");
    const emptyEl = document.getElementById("library-empty");

    if (!searchInput || !listEl) return;

    const fileItems = Array.from(listEl.querySelectorAll("li.library-file"));
    const totalFiles = fileItems.length;
    const searchIndex = new Map();

    function normalizeText(value) {
        return (value || "").normalize("NFKC").toLowerCase();
    }

    function buildSearchEntry(raw) {
        const norm = normalizeText(raw);
        return {
            raw: norm,
            spaced: norm.replace(/[_/\-]+/g, " ").replace(/\s+/g, " ").trim(),
            joined: norm.replace(/[_/\-]+/g, ""),
        };
    }

    fileItems.forEach((li) => {
        searchIndex.set(li, buildSearchEntry(li.dataset.search));
    });

    function matchesTerm(entry, term) {
        if (entry.raw.includes(term)) return true;
        const spaced = term.replace(/[_/\-]+/g, " ").replace(/\s+/g, " ").trim();
        if (spaced && entry.spaced.includes(spaced)) return true;
        const joined = term.replace(/[_/\-]+/g, "");
        return Boolean(joined) && entry.joined.includes(joined);
    }
    const tocItems = new Map();
    if (tocEl) {
        tocEl.querySelectorAll(".library-toc-item").forEach((li) => {
            if (li.dataset.group) tocItems.set(li.dataset.group, li);
        });
    }

    const headerEl = document.querySelector(".wrapper > header") || document.querySelector("header");
    const footerEl = document.querySelector(".wrapper > footer") || document.querySelector("footer");
    const MIN_SIDEBAR_HEIGHT = 160;
    const SIDEBAR_GAP = 16;
    const desktopMediaQuery = typeof window.matchMedia === "function"
        ? window.matchMedia("(min-width: 961px) and (min-height: 540px)")
        : null;

    function isDesktopViewport() {
        return desktopMediaQuery
            ? desktopMediaQuery.matches
            : window.innerWidth >= 961 && window.innerHeight >= 540;
    }

    function isSidebarLayout() {
        return isDesktopViewport() && (!tocEl || !tocEl.classList.contains("is-inline-fallback"));
    }

    function getHeaderClearanceBottom(el) {
        const headerRect = el.getBoundingClientRect();
        let contentBottom = headerRect.top;
        el.querySelectorAll("*").forEach((child) => {
            const rect = child.getBoundingClientRect();
            if (rect.height > 0 && rect.bottom > contentBottom) {
                contentBottom = rect.bottom;
            }
        });
        return Math.max(headerRect.bottom, contentBottom + SIDEBAR_GAP);
    }

    function getFooterClearanceTop(el) {
        const footerRect = el.getBoundingClientRect();
        let contentTop = footerRect.bottom;
        el.querySelectorAll("*").forEach((child) => {
            const rect = child.getBoundingClientRect();
            if (rect.height > 0 && rect.top < contentTop) {
                contentTop = rect.top;
            }
        });
        return Math.min(footerRect.top, contentTop) - SIDEBAR_GAP;
    }

    function clearTocLayoutVars() {
        if (!tocEl) return;
        tocEl.style.removeProperty("--library-toc-top");
        tocEl.style.removeProperty("--library-toc-bottom");
        tocEl.style.removeProperty("--library-toc-left");
        tocEl.style.removeProperty("--library-toc-width");
    }

    function updateTocLayout() {
        if (!tocEl) return;

        if (!isDesktopViewport()) {
            tocEl.classList.remove("is-inline-fallback");
            clearTocLayoutVars();
            return;
        }

        const headerPos = headerEl ? getComputedStyle(headerEl).position : "";
        const footerPos = footerEl ? getComputedStyle(footerEl).position : "";

        let tocTop = 245;
        let tocLeft = 50;
        let tocWidth = 265;
        if (headerEl && headerPos === "fixed") {
            const headerRect = headerEl.getBoundingClientRect();
            tocTop = Math.ceil(getHeaderClearanceBottom(headerEl));
            tocLeft = Math.round(headerRect.left);
            if (headerRect.width > 0) {
                tocWidth = Math.min(265, Math.round(headerRect.width));
            }
        }

        const viewportHeight = document.documentElement.clientHeight || window.innerHeight;
        let tocBottom = 155;
        if (footerEl && footerPos === "fixed") {
            const footerClearanceTop = getFooterClearanceTop(footerEl);
            tocBottom = Math.ceil(Math.max(50, viewportHeight - footerClearanceTop));
        }

        const availableHeight = viewportHeight - tocTop - tocBottom;
        const shouldFallbackInline = availableHeight < MIN_SIDEBAR_HEIGHT;
        tocEl.classList.toggle("is-inline-fallback", shouldFallbackInline);

        if (shouldFallbackInline) {
            clearTocLayoutVars();
        } else {
            tocEl.style.setProperty("--library-toc-top", `${tocTop}px`);
            tocEl.style.setProperty("--library-toc-bottom", `${tocBottom}px`);
            tocEl.style.setProperty("--library-toc-left", `${tocLeft}px`);
            tocEl.style.setProperty("--library-toc-width", `${tocWidth}px`);
        }
    }

    function syncLayoutAndFilter() {
        updateTocLayout();
        applyFilter();
    }

    function applyFilter() {
        const raw = normalizeText(searchInput.value).trim();
        const terms = raw ? raw.split(/\s+/) : [];
        if (clearBtn) clearBtn.classList.toggle("hidden", !raw);
        if (tocEl) tocEl.classList.toggle("hidden", Boolean(raw) && !isSidebarLayout());

        let visibleFiles = 0;
        listEl.querySelectorAll(".library-tree-root").forEach((root) => {
            let rootVisible = false;
            const branches = root.querySelectorAll(".library-tree-branch");
            if (branches.length > 0) {
                branches.forEach((branch) => {
                    let branchVisible = false;
                    branch.querySelectorAll("li.library-file").forEach((li) => {
                        const entry = searchIndex.get(li) || buildSearchEntry(li.dataset.search);
                        const ok = terms.every((t) => matchesTerm(entry, t));
                        li.classList.toggle("hidden", !ok);
                        if (ok) {
                            branchVisible = true;
                            visibleFiles++;
                        }
                    });
                    branch.classList.toggle("hidden", !branchVisible);
                    if (branchVisible) rootVisible = true;
                });
            } else {
                root.querySelectorAll("li.library-file").forEach((li) => {
                    const entry = searchIndex.get(li) || buildSearchEntry(li.dataset.search);
                    const ok = terms.every((t) => matchesTerm(entry, t));
                    li.classList.toggle("hidden", !ok);
                    if (ok) {
                        rootVisible = true;
                        visibleFiles++;
                    }
                });
            }
            root.classList.toggle("hidden", !rootVisible);
            const tocItem = tocItems.get(root.id);
            if (tocItem) tocItem.classList.toggle("is-dimmed", Boolean(raw) && !rootVisible);
        });

        if (emptyEl) emptyEl.classList.toggle("hidden", visibleFiles > 0);
        if (statusEl) {
            statusEl.textContent = raw
                ? `${visibleFiles} / ${totalFiles} 件表示`
                : `全 ${totalFiles} 件`;
        }
    }

    searchInput.addEventListener("input", applyFilter);
    window.addEventListener("resize", syncLayoutAndFilter);
    window.addEventListener("load", syncLayoutAndFilter);
    if (document.fonts && document.fonts.ready) {
        document.fonts.ready.then(syncLayoutAndFilter);
    }
    if (typeof ResizeObserver === "function") {
        const ro = new ResizeObserver(syncLayoutAndFilter);
        if (headerEl) ro.observe(headerEl);
        if (footerEl) ro.observe(footerEl);
    }

    if (clearBtn) {
        clearBtn.addEventListener("click", () => {
            searchInput.value = "";
            applyFilter();
            searchInput.focus();
        });
    }

    document.addEventListener("keydown", (e) => {
        if (
            e.key === "/" &&
            document.activeElement !== searchInput &&
            !(document.activeElement && /^(INPUT|TEXTAREA|SELECT)$/.test(document.activeElement.tagName)) &&
            !e.ctrlKey &&
            !e.metaKey &&
            !e.altKey
        ) {
            e.preventDefault();
            searchInput.focus();
        } else if (e.key === "Escape" && document.activeElement === searchInput && searchInput.value) {
            searchInput.value = "";
            applyFilter();
        }
    });

    const roots = Array.from(listEl.querySelectorAll(".library-tree-root"));
    function updateActiveToc() {
        if (!tocItems.size) return;
        let currentId = null;
        for (const root of roots) {
            if (root.classList.contains("hidden")) continue;
            if (currentId === null) currentId = root.id;
            if (root.getBoundingClientRect().top <= 120) {
                currentId = root.id;
            }
        }
        tocItems.forEach((li, id) => li.classList.toggle("is-active", id === currentId));
    }

    window.addEventListener("scroll", updateActiveToc, { passive: true });
    syncLayoutAndFilter();
    updateActiveToc();
})();
