//
//  placesHtml.js
//
//  Created by Alezia Kurdis, August 30th, 2025.
//  Copyright 2025-2026 Overte e.V.
//
//  javascript for the HTML UI of the Places App.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//  SPDX-License-Identifier: Apache-2.0
//
var thisPageName = "places.html";        
var currentPath = window.location.protocol + "//" + window.location.host + window.location.pathname;
var ROOTPATH = currentPath.replace(thisPageName, "");
var channel = "com.overte.places";

var placeList = [];
var currentLocation = "";
var warning = "";
var metaverseList = [];

var lifeOnlyFilter = false;

var localFilter = true;
var federationFilter = true;
var externalFilter = true; 

var maturityFilter = ["adult", "mature", "teen", "everyone", "unrated"];
var seachedFieldsFilter = ["name", "description", "owners", "tags"];

var NUMBER_OF_RECORDS_PER_LOAD = 20;
var loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
var currentListFormat = "PLACES";

var locationBookmarks = {};
var bookmarkEditMode = false;

//LISTENER FROM JS FILE:
EventBridge.scriptEventReceived.connect(function (message) {
    if (message.channel === channel && message.action === "PLACE_DATA") {
        placeList = [];
        placeList = message.data;
        warning = message.warning;
        metaverseList = message.metaverseServers;
        generateContent();
    }
    if (message.channel === channel && message.action === "CURRENT_LOCATION") {
        currentLocation = message.data;
        displayCurrentLocation();
    }
    if (message.channel === channel && message.action === "MATURITY_FILTER") {
        maturityFilter = message.filter;
        displayMaturityFilter();
    }
    if (message.channel === channel && message.action === "BOOKMARKS_DATA") {
        locationBookmarks = message.data;
        if (currentListFormat === "BOOKMARKS") {
            generateContent();
        }
    }
});

var goSignal = {
    "channel": channel,
    "action": "READY_FOR_CONTENT"
    };
    
EventBridge.emitWebEvent(JSON.stringify(goSignal));

function reload() {
    var goSignal = {
        "channel": channel,
        "action": "READY_FOR_CONTENT"
        };
        
    EventBridge.emitWebEvent(JSON.stringify(goSignal));
    closeDetail();
}


function displayCurrentLocation() {
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    document.getElementById("currentLocation").value = currentLocation;
}

function toggleBookmarkEditMode() {
    if (bookmarkEditMode) {
        bookmarkEditMode = false;
        document.getElementById("bookmarkEditMode").className = "bookmarkActionOff";
    } else {
        bookmarkEditMode = true;
        document.getElementById("bookmarkEditMode").className = "bookmarkActionOn";
    }
    generateContent();
}

function deleteBookmark(name) {
    let bookmarkOrder = {
        "channel": channel,
        "action": "DELETE_BOOKMARK",
        "name": name
    };
    EventBridge.emitWebEvent(JSON.stringify(bookmarkOrder));
}

function renameBookmark(name, url) {
    document.getElementById("originalName").value = name;
    document.getElementById("nameRenameBookmark").value = name;
    document.getElementById("bookmarkUrl").innerHTML = escapeHTML(url);
    document.getElementById("urlRenameBookmark").value = url;
    document.getElementById("bookmarkEditorAddUi").style.display = "none";
    document.getElementById("bookmarkEditorRenameUi").style.display = "block";
    document.getElementById("bookmarkNameEditor").style.transform = "translateX(0%)";
}

function requestBookmarkToRename() {
    let originalName = document.getElementById("originalName").value;
    let name = document.getElementById("nameRenameBookmark").value;
    let url = document.getElementById("urlRenameBookmark").value;
    if (name === originalName) { 
        return;
    } else {
        let bookmarkOrder = {
            "channel": channel,
            "action": "RENAME_BOOKMARK",
            "originalName": originalName,
            "name": name,
            "url": url
        };
        EventBridge.emitWebEvent(JSON.stringify(bookmarkOrder));
        cancelBookMarkAction();
    }
}

function addBookmark() {
    document.getElementById("nameAddBookmark").value = getPossiblePlaceName(currentLocation);
    document.getElementById("bookmarkEditorAddUi").style.display = "block";
    document.getElementById("bookmarkEditorRenameUi").style.display = "none";
    document.getElementById("bookmarkNameEditor").style.transform = "translateX(0%)";
}

function requestBookmarkToAdd() {
    let name = document.getElementById("nameAddBookmark").value;
    if (name === "") { 
        return; 
    } else {
        let bookmarkOrder = {
            "channel": channel,
            "action": "ADD_BOOKMARK",
            "name": name
        };
        EventBridge.emitWebEvent(JSON.stringify(bookmarkOrder));
        cancelBookMarkAction();
    }
}

function setHomeBookmark() {
    let bookmarkOrder = {
        "channel": channel,
        "action": "SET_HOME"
    };
    EventBridge.emitWebEvent(JSON.stringify(bookmarkOrder));
}

function cancelBookMarkAction() {
    document.getElementById("bookmarkNameEditor").style.transform = "translateX(-100%)";
}

function getPossiblePlaceName(url) {
    if (url.slice(0, 5).toLowerCase() === "hifi:") {
        return url.split("/")[2];
    } else {
        return url.match(/([^\/]+)\.json(?:\?.+)?$/)[1];
    }
}

function sortDomainsOrder(a, b) {
    var orderA = a.domainOrder.toUpperCase();
    var orderB = b.domainOrder.toUpperCase();
    if (orderA > orderB) {
        return 1;    
    } else if (orderA < orderB) {
        return -1;
    }
    if (a.domainOrder > b.domainOrder) {
        return 1;    
    } else if (a.domainOrder < b.domainOrder) {
        return -1;
    }
    return 0;
}

function generateContent() {
    let searchedText = document.getElementById("search").value;
    document.getElementById("placesFiltersBar").style.display = "none";
    document.getElementById("bookmarkToolBar").style.display = "none";
    
    if (currentListFormat === "REGIONS") {
        //Display directory services page here
        
        var formattedMetaverseList = "";
        var metaverseCounter = 0;
        
        for (var m = 0; m < metaverseList.length; m++) {
            if (metaverseCounter === loadRecordsUpTo) {
                //Display Load More button
                formattedMetaverseList = formattedMetaverseList + "<div id='loadMore'><button id='loadMoreBtn' onClick='loadMore();'>LOAD MORE...</button></div>";
                break;
            }

            var regionStyle = "";
            if (metaverseList[m].order === "A") {
                if (metaverseList[m].name === "") {
                    regionStyle = " style='background-color: #574000;";
                } else {
                    regionStyle = " style='background-color: #574000; height: 110px;'";
                }
            } else if (metaverseList[m].order === "F") {
                if (metaverseList[m].name === "") {
                    regionStyle = " style='background-color: #00571e;";
                } else {
                    regionStyle = " style='background-color: #00571e; height: 110px;'";
                }
            } else if (metaverseList[m].order === "Z") { 
                regionStyle = " style='background-color: #004d57;'";
            }

            var serverInError = "";
            if (metaverseList[m].error) {
                serverInError = "&#128128; ";
            }

            formattedMetaverseList = formattedMetaverseList + "<div class = 'placeEntry' id='place-" + metaverseList[m].url + "'" + regionStyle + "><div class = 'blur'>";
            formattedMetaverseList = formattedMetaverseList + "<table class='placeTable'>";
            formattedMetaverseList = formattedMetaverseList + "    <tr valign = 'top'>";
            formattedMetaverseList = formattedMetaverseList + "        <td width='2%'></td>";
            formattedMetaverseList = formattedMetaverseList + "        <td align='left' width='75%' ><font class= 'metaverseTitle region-" + metaverseList[m].region.toUpperCase() + "' >" + serverInError + metaverseList[m].url + "</font></td>";
            if (!metaverseList[m].pinned) {
                formattedMetaverseList = formattedMetaverseList + "        <td align='right' ><span style='padding: 0%; cursor: pointer;' onclick='pinMetaverse(" + m + ", true);'><img src='icons/notpinned.png' width='26' height='26' draggable='false'></span></td>";
            } else {
                formattedMetaverseList = formattedMetaverseList + "        <td align='right' ><span style='padding: 0%; cursor: pointer;' onclick='pinMetaverse(" + m + ", false);'><img src='icons/pinned.png' width='26' height='26' draggable='false'></span></td>";                        
            }
            formattedMetaverseList = formattedMetaverseList + "    </tr>";

            if (metaverseList[m].region.toUpperCase() !== "EXTERNAL") {
                if (metaverseList[m].name !== "") {
                    
                    var shortMetaverseDescription = metaverseList[m].description.substr(0, 55);
                    if (shortMetaverseDescription.slice(-1) !== ".") {
                        shortMetaverseDescription = shortMetaverseDescription + "...";
                    }
                    var metaverseHome = "";
                    if (metaverseList[m].default_place !== "" && metaverseList[m].region.toUpperCase() === "LOCAL") {
                        var homeUrl = "hifi://" + metaverseList[m].default_place;
                        metaverseHome = "<span onclick='teleport(" + '"", "' + homeUrl + '"' + "); return false;'><font class='welcome'>Welcome area</font></span>";
                    }
                    
                    formattedMetaverseList = formattedMetaverseList + "<tr><td width='2%'></td><td align='left' colspan='2'><font class= 'metaverseTitle' >" + metaverseList[m].name + " " + metaverseHome + "</font></td></tr>";
                    formattedMetaverseList = formattedMetaverseList + "<tr><td width='2%'></td><td align='left' colspan='2'><font class= 'metaverseDescription' >" + shortMetaverseDescription + "</font></td></tr>";
                }
            }
            formattedMetaverseList = formattedMetaverseList + "</table>";

            formattedMetaverseList = formattedMetaverseList + "<table class='placeTable'>";
            formattedMetaverseList = formattedMetaverseList + "    <tr valign='middle'>";
            formattedMetaverseList = formattedMetaverseList + "        <td width='2%'></td>";
            if (!metaverseList[m].fetch) {
                formattedMetaverseList = formattedMetaverseList + "        <td align='left' width='50%'><span style='padding: 0%; cursor: pointer;' onclick='fetchMetaverse(" + m + ", true);'><img src='icons/notfetched.png' width='40' height='16' draggable='false'></span></td>";
            } else {
                formattedMetaverseList = formattedMetaverseList + "        <td align='left' width='50%'><span style='padding: 0%; cursor: pointer;' onclick='fetchMetaverse(" + m + ", false);'><img src='icons/fetched.png' width='40' height='16' draggable='false'></span></td>";                        
            }                        
            formattedMetaverseList = formattedMetaverseList + "        <td align='right' width='50%' ><font class='metaverseRegion region-" + metaverseList[m].region.toUpperCase() + "'>" + metaverseList[m].region.toUpperCase() + "</font></td>";
            formattedMetaverseList = formattedMetaverseList + "    </tr>";
            formattedMetaverseList = formattedMetaverseList + "</table>";

            formattedMetaverseList = formattedMetaverseList + "</div></div>";

            metaverseCounter++;
            
        }

        formattedMetaverseList = formattedMetaverseList + "<div class = 'addMsEntry'><input type = 'text' id='addMS'> <button id='addMsBtn' onclick='addMS();'>&plus;</button></div>";
        formattedMetaverseList = formattedMetaverseList + "<div id='reloading'></div>";

        document.getElementById("searchFiltersBar").style.display = "none";

        document.getElementById("list_content").innerHTML = formattedMetaverseList;

        var metaversePageInfo = " nodes";
        if (metaverseCounter <= 1) {
            metaversePageInfo = " node";
        }
        document.getElementById("listInfo").innerHTML = metaverseCounter + metaversePageInfo + " of " + metaverseList.length + ".";
    } else if (currentListFormat === "BOOKMARKS") { 
        // ########## BOOKMARK ############
        var formattedBookmarkList = "";
        var bookmarksCounter = 0;
        var totalBookmarksCounter = 0;
    
        document.getElementById("searchFiltersBar").style.display = "none";
        document.getElementById("bookmarkToolBar").style.display = "inline-block";

        for (const [name, url] of Object.entries(locationBookmarks)) {
            let lowerCasename = name.toLowerCase();
            if (lowerCasename.indexOf(searchedText.toLowerCase()) !== -1) {
            
                let bookmarkType = "Unknown";
                if (url.slice(0, 5).toLowerCase() === "hifi:") {
                    bookmarkType = "Domain";
                } else if ((url.split("?")[0]).slice(-5).toLowerCase() === ".json") {
                    bookmarkType = "Serverless";
                }
                
                formattedBookmarkList += "<div class='bookmarkEntry" + bookmarkType + "' id='bookmark-" + bookmarksCounter + "'>";
                formattedBookmarkList += "<table style = 'width: 100%; height: 100%; border-collapse: collapse;'>";
                formattedBookmarkList += "<tr><td class='bookmarkName'>";
                formattedBookmarkList += "<span class='bookmark' onclick='teleport(" + '""' + ", " + escapeStringHTML(url) + "); return false;'>" + truncateString(escapeHTML(name), 37) + "</span>";
                formattedBookmarkList += "</td><td class='bookmarkActions'>";
                if (bookmarkEditMode) {
                    formattedBookmarkList += "<a class='bookmarkInlineAction' onClick='renameBookmark(" + escapeStringHTML(name) + ", " + escapeStringHTML(url) + "); return false;'>s</a>";
                    formattedBookmarkList += "&nbsp;";
                    formattedBookmarkList += "<a class='bookmarkInlineDelete' onClick='deleteBookmark(" + escapeStringHTML(name) + "); return false;'>w</a>";
                } else {
                    formattedBookmarkList += "<a class='bookmarkInlineAction' onClick='copyPlaceURL(" + escapeStringHTML(url) + "); return false;'>.</a>";
                    formattedBookmarkList += "&nbsp;";
                    formattedBookmarkList += "<a class='bookmarkInlineAction' onClick='rezPortal(" + escapeStringHTML(name) + ", " + escapeStringHTML(url) + ", " + escapeStringHTML(name + url) + "); return false;'>/</a>";
                }
                formattedBookmarkList += "</td></tr>";
                formattedBookmarkList += "</table>";
                formattedBookmarkList += "</div>";

                bookmarksCounter++;
            }
            totalBookmarksCounter++;
        }

        document.getElementById("list_content").innerHTML = formattedBookmarkList;
        
        var bookmarksPageInfo = " bookmarks";
        if (bookmarksCounter <= 1) {
            bookmarksPageInfo = " bookmark";
        }
        document.getElementById("listInfo").innerHTML = bookmarksCounter + bookmarksPageInfo + " of " + totalBookmarksCounter + ".";
        // ########## END BOOKMARK ############
        
    } else {
        document.getElementById("placesFiltersBar").style.display = "inline-block";
        var placeRecords = placeList.slice();

        if (currentListFormat === "DOMAINS") {
            placeRecords.sort(sortDomainsOrder);
        }

        var currentDomain = "";
        var counter = 0;
        var formatedList = "";

        if (warning !== "") {
            formatedList = formatedList + "<div class='warningEntry'>";
            formatedList = formatedList + "<table class='warningTable'>";
            formatedList = formatedList + "<tr>";
            formatedList = formatedList + "<td width='5%'>&nbsp;</td>";
            formatedList = formatedList + "<td width='95%' valign='top' class='warningTitle'>" + warning + "</td>";
            formatedList = formatedList + "</tr>";
            formatedList = formatedList + "</table>";
            formatedList = formatedList + "</div>";                    
        }

        for (var i = 0; i < placeRecords.length; i++) {
            if (counter === loadRecordsUpTo) {
                //Display Load More button
                formatedList = formatedList + "<div id='loadMore'><button id='loadMoreBtn' onClick='loadMore();'>LOAD MORE...</button></div>";
                break;
            }


            /*
            Here's where you generate the list.
            This is the data that you can use to build each portal:
            
                placeRecords[i].order
                    //String (Just a sequence used to establish the current ordering. 
                    //No expected to be use, the list is already sorted based on it for you when the page get the data.)
                
                placeRecords[i].category
                    //STRING (Possible Values: 
                        //"A" = Attraction (places that have a thumbnail to attact trafic)
                        //"Z" = Other (places that have no tumbnail to not attract trafic, since it's not an attraction.)
                        //"Z" = Utilitary things like localhost
                        //The ordering is already sorting the event in top of the list.
                        //You could also have checked if the thumbnail exist or not.
                        
                placeRecords[i].accessStatus
                    //String (Possible values: FULL/LIFE/NOBODY 
                    //This indicates if there are presence of people or not, and if the domain is at full capacity.
                    //This will be used to display "Life" indicator (green) or "Full" (red)
                    
                placeRecords[i].domainAccessStatus
                    //String (Possible values: FULL/LIFE/NOBODY 
                    //This indicates if there are presence of people or not, and if the domain is at full capacity.
                    //This will be used to display "Life" indicator (green) or "Full" (red)
                    //But this one is overridden in case there is a place specific count to 0.
                    
                placeRecords[i].name
                    //String (This is the name of the Place. We might want a keyword filter based on this content)
                    
                placeRecords[i].description
                    //String (This is the description of the Place. We might want a keyword filter based on this content)
                    //To display in a place detail tab?
                    
                placeRecords[i].thumbnail
                    String (This is the url of the place picture)
                    
                placeRecords[i].maturity
                     String | "unrated", "adult", "mature", "teen", "everyone" (we might want a filter based on that)
                     
                placeRecords[i].address
                    String (This is the hifi url of the place. To make a teleporter link, use the function teleport(placeID, address))
                    
                placeRecords[i].current_attendance
                    Number (The number of people currently in the Domain. domain.num_users)
                    
                placeRecords[i].place_attendance
                    Number (The number of people currently in this specific Place in the domain. Default -1, available only if the place is in the domain where the user is currently connected to. In that case, it must be 0 or greater)
                
                placeRecords[i].id
                    String (This is the place ID, this can be used for any external storage)
                    
                placeRecords[i].visibility
                    String | 'open', 'friends', 'connections', 'private' 
                    (for now only "open" are return by the api, so nothing to do with this. 
                    Eventually, if we could have something to know if Annonymous are allowed, 
                    we could disply but lock the place where anonymous are not welcome, if the connected user is anonnymous. 
                    So they might see an interest to get an account.)
                    
                placeRecords[i].capacity
                    Number (Would be the max number of user allowed in the targetted domain.)
                    
                placeRecords[i].tags
                    String: Preformated list of tags
                    
                placeRecords[i].managers
                    String: Preformated list of owners
                    
                placeRecords[i].domain
                    String: Name of the domain where the place is.
                    
                placeRecords[i].domainOrder
                    String: (Just a sequence used to establish the "per Domain" list).
                    
                placeRecords[i].metaverseServer
                    String: Metaverse server identifier (base url)
                    
                placeRecords[i].metaverseRegion
                    String: metaverse server regionality: local, federation, external 
            
            */
            if (searchedText !== "") {
                displaySearchFieldsFilter();
                document.getElementById("searchFiltersBar").style.display = "inline-block";
            } else {
                document.getElementById("searchFiltersBar").style.display = "none";
            }

            var lowerCasePlaceName = placeRecords[i].name.toLowerCase();
            var lowerCasePlaceDescription = placeRecords[i].description.toLowerCase();
            var lowerCasePlaceManagers = placeRecords[i].managers.toLowerCase();
            var lowerCasePlaceTags = placeRecords[i].tags.toLowerCase();
            if ((localFilter && placeRecords[i].metaverseRegion === "local") || 
                (federationFilter && placeRecords[i].metaverseRegion === "federation") || 
                (externalFilter && placeRecords[i].metaverseRegion === "external")) {
                if ((lifeOnlyFilter && placeRecords[i].accessStatus !== "NOBODY") || !lifeOnlyFilter) { 
                    if ( maturityFilter.indexOf(placeRecords[i].maturity) !== -1){
                        if ((lowerCasePlaceName.indexOf(searchedText.toLowerCase()) !== -1 && seachedFieldsFilter.indexOf("name") !== -1) ||
                            (lowerCasePlaceDescription.indexOf(searchedText.toLowerCase()) !== -1 && seachedFieldsFilter.indexOf("description") !== -1) ||
                            (lowerCasePlaceManagers.indexOf(searchedText.toLowerCase()) !== -1 && seachedFieldsFilter.indexOf("owners") !== -1) ||
                            (lowerCasePlaceTags.indexOf(searchedText.toLowerCase()) !== -1 && seachedFieldsFilter.indexOf("tags") !== -1) ) { 
                            
                            if (currentListFormat === "DOMAINS" && currentDomain !== placeRecords[i].domain) {

                                var capacity = "?";
                                if (placeRecords[i].capacity !== 0) {
                                    capacity = placeRecords[i].capacity;
                                }

                                //display Domain section
                                formatedList = formatedList + "<div id='domainEntry' class='domainEntry'>";
                                formatedList = formatedList + "<table class='domainTable'>";
                                formatedList = formatedList + "<tr>";
                                formatedList = formatedList + "<td width='5%'>&nbsp;</td>";
                                formatedList = formatedList + "<td width='70%' valign='top' class='domainTitle'>" + placeRecords[i].domain + "</td>";
                                formatedList = formatedList + "<td width='25%' align='right' valign='top'><font class='domain-nbrUser " + placeRecords[i].domainAccessStatus + "'><font class='domain-nbrUser_small'>USERS:</font> " + placeRecords[i].current_attendance + "</font>";
                                formatedList = formatedList + "<font class='domain-capacity'><br>CAPACITY: " + capacity + "</font></td>";
                                formatedList = formatedList + "</tr>";
                                formatedList = formatedList + "</table>";
                                formatedList = formatedList + "</div>";

                                currentDomain = placeRecords[i].domain;
                            }

                            var moreStyle = "";
                            if (placeRecords[i].category === "A") {
                                moreStyle = " style='background-image: url(" + placeRecords[i].thumbnail + "); background-repeat: no-repeat; background-position: 50% 50%; background-size: cover;'";
                            } else if (placeRecords[i].category === "Z") {
                                moreStyle = " style='background-color: #364a6e;'";
                            }
                            
                            var maxCharNumber = 55;
                            if (currentListFormat === "PLACES" && placeRecords[i].category === "A") {
                                maxCharNumber = 110;
                            }
                            if (currentListFormat === "PLACES" && i === 0) {
                                maxCharNumber = 180;
                            }
                            var shortenedDescription = placeRecords[i].description.substr(0, maxCharNumber);
                            if (shortenedDescription.slice(-1) !== ".") {
                                shortenedDescription = shortenedDescription + "...";
                            }

                            var placeUrl = "hifi://" + placeRecords[i].name;
                            if (placeRecords[i].metaverseRegion !== "local") {
                                placeUrl = "hifi://" + placeRecords[i].address;
                            }
                            if (placeRecords[i].name === "tutorial") {
                                placeUrl = "file:///~/serverless/tutorial.json";
                            }

                            var promotedblur = "";
                            var promoted = "";
                            var placeTitlePromoted = "";
                            var prompotionDescHeight = "";
                            if (currentListFormat === "PLACES" && placeRecords[i].category === "A") {
                                promoted = " placeEntryMediumSize";
                                promotedblur = " promotedblur";
                                prompotionDescHeight = " style='height: 60px; '";
                            }
                            if (currentListFormat === "PLACES" && i === 0) {
                                promotedblur = " promotedblur";
                                promoted = " placeEntryLargeSize";
                                placeTitlePromoted = " placeTitlePromoted";
                                prompotionDescHeight = " style='height: 175px; '";
                            }
                            //Add the place to the list

                            formatedList = formatedList + "<div class = 'placeEntry" + promoted + "' id='place-" + placeRecords[i].id + "'" + moreStyle + "><div class = 'blur" + promotedblur + "'>";
                            formatedList = formatedList + "<table class='placeTable'>";
                            formatedList = formatedList + "    <tr valign = 'top'>";
                            formatedList = formatedList + "        <td width='2%'></td>";                                
                            formatedList = formatedList + "        <td align='left' width='75%' onclick='teleport(" + '"' + placeRecords[i].id + '"' + ", " + '"' + placeUrl + '"' + "); return false;'><a class= 'placeTitle" + placeTitlePromoted + "' href='javascript:void(0)' onclick='teleport(" + '"' + placeRecords[i].id + '"' + ", " + '"' + placeUrl + '"' + "); return false;'>" + placeRecords[i].name + "</a></td>";
                            if (placeRecords[i].category !== "Z") {
                                formatedList = formatedList + "        <td align='right' ><span style='padding: 0%; cursor: pointer;' onclick='openDetail(" + '"' + placeRecords[i].id + '"' + ")'><img src='icons/info.png' width='26' height='26' draggable='false'></span></td>";
                            }
                            formatedList = formatedList + "    </tr>";
                            formatedList = formatedList + "</table>";
                            if (placeRecords[i].category !== "Z") {
                                var indicator = "&#9603;";
                                if (placeRecords[i].accessStatus !== "NOBODY" && placeRecords[i].place_attendance > 0) {
                                    indicator = "" + placeRecords[i].place_attendance;
                                }
                                formatedList = formatedList + "<table class='placeTable'" + prompotionDescHeight + ">";
                                formatedList = formatedList + "    <tr valign = 'bottom'>";
                                formatedList = formatedList + "        <td width='2%'></td>";
                                formatedList = formatedList + "        <td align='left' width='88%' class='place-entry-description' onclick='teleport(" + '"' + placeRecords[i].id + '"' + ", " + '"' + placeUrl + '"' + "); return false;'>" + shortenedDescription + "</td>";
                                formatedList = formatedList + "        <td align='right' class='presenceOfLife-" + placeRecords[i].accessStatus + "'>" + indicator + "</td>";
                                formatedList = formatedList + "    </tr>";
                                formatedList = formatedList + "</table>";
                            }
                            formatedList = formatedList + "</div></div>";

                            counter++;
                        }
                    }
                }
            }
        }
        document.getElementById("list_content").innerHTML = formatedList;
        
        var placeInfo = " places";
        if (counter <= 1) {
            placeInfo = " place";
        }
        document.getElementById("listInfo").innerHTML = counter + placeInfo + " of " + placeRecords.length + ".";
    }
}

function loadMore() {
    loadRecordsUpTo = loadRecordsUpTo + NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}

function teleport(placeID, address) {
    var teleportOrder = {
        "channel": channel,
        "action": "TELEPORT",
        "placeID": placeID,
        "address": address
        };
    EventBridge.emitWebEvent(JSON.stringify(teleportOrder));
    reload();
}

function rezPortal(name, address, placeID) {
    var portalOrder = {
        "channel": channel,
        "action": "REQUEST_PORTAL",
        "name": name,
        "address": address,
        "placeID": placeID
        };
    EventBridge.emitWebEvent(JSON.stringify(portalOrder));
    closeDetail();
}

function copyPlaceURL(address) {
    var portalOrder = {
        "channel": channel,
        "action": "COPY_URL",
        "address": address
        };
    EventBridge.emitWebEvent(JSON.stringify(portalOrder));
    
}

function goHome() {
    var message = {
        "channel": channel,
        "action": "GO_HOME"
        };
    EventBridge.emitWebEvent(JSON.stringify(message));
}

function goBack() {
    var message = {
        "channel": channel,
        "action": "GO_BACK"
        };
    EventBridge.emitWebEvent(JSON.stringify(message));
}

function goForward() {
    var message = {
        "channel": channel,
        "action": "GO_FORWARD"
        };
    EventBridge.emitWebEvent(JSON.stringify(message));
}

function pinMetaverse(metaverseIndex, pinned) {
    var message = {
        "channel": channel,
        "action": "PIN_META",
        "metaverseIndex": metaverseIndex,
        "value": pinned
        };
    EventBridge.emitWebEvent(JSON.stringify(message));
    document.getElementById("reloading").innerHTML = "RELOADING...";
    sleepFor(210);
    reload();
}

function fetchMetaverse(metaverseIndex, fetch) {
    var message = {
        "channel": channel,
        "action": "FETCH_META",
        "metaverseIndex": metaverseIndex,
        "value": fetch
        };
    EventBridge.emitWebEvent(JSON.stringify(message));
    document.getElementById("reloading").innerHTML = "RELOADING...";
    sleepFor(210);
    reload();
}

function filterLifeOnly() {
    if (lifeOnlyFilter) {
        lifeOnlyFilter = false;
        document.getElementById("presenceOfLife").className = "filterLifeOff";
    } else {
        lifeOnlyFilter = true;
        document.getElementById("presenceOfLife").className = "lifeFilterOn";
    }
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}

function filterRegion(region) {
    if (region === "local") {
        if (localFilter) {
            localFilter = false;
            document.getElementById("localPlacesFilter").className = "filterRegionOff";
        } else {
            localFilter = true;
            document.getElementById("localPlacesFilter").className = "localFilterOn";
        }                
    }
    if (region === "federation") {
        if (federationFilter) {
            federationFilter = false;
            document.getElementById("fedPlacesFilter").className = "filterRegionOff";
        } else {
            federationFilter = true;
            document.getElementById("fedPlacesFilter").className = "federationFilterOn";
        }                
    }
    if (region === "external") {
        if (externalFilter) {
            externalFilter = false;
            document.getElementById("extPlacesFilter").className = "filterRegionOff";
        } else {
            externalFilter = true;
            document.getElementById("extPlacesFilter").className = "externalFilterOn";
        }
    }

    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}

function filterMaturity(targeted) {
    if (maturityFilter.indexOf(targeted) === -1) {
        maturityFilter.push(targeted);
    } else {
        maturityFilter = arrayRemove(maturityFilter, targeted);
    }
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;

    var messageSent = {
        "channel": channel,
        "action": "SET_MATURITY_FILTER",
        "filter": maturityFilter
        };
    EventBridge.emitWebEvent(JSON.stringify(messageSent));

    displayMaturityFilter();
    generateContent();
}

function filterSearchField(targeted) {
    if (seachedFieldsFilter.indexOf(targeted) === -1) {
        seachedFieldsFilter.push(targeted);
    } else {
        seachedFieldsFilter = arrayRemove(seachedFieldsFilter, targeted);
    }
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    displaySearchFieldsFilter();
    generateContent();            
}

function arrayRemove(arr, value) {
    return arr.filter(function(ele){
        return ele != value;
    });
}

function displayMaturityFilter() {
    if (maturityFilter.indexOf("adult") === -1) {
        document.getElementById("maturityAdult").className = "filterOff";
    } else {
        document.getElementById("maturityAdult").className = "adultFilterOn";
    }

    if (maturityFilter.indexOf("mature") === -1) {
        document.getElementById("maturityMature").className = "filterOff";
    } else {
        document.getElementById("maturityMature").className = "matureFilterOn";
    } 
    
    if (maturityFilter.indexOf("teen") === -1) {
        document.getElementById("maturityTeen").className = "filterOff";
    } else {
        document.getElementById("maturityTeen").className = "teenFilterOn";
    }

    if (maturityFilter.indexOf("everyone") === -1) {
        document.getElementById("maturityEveryone").className = "filterOff";
    } else {
        document.getElementById("maturityEveryone").className = "everyoneFilterOn";
    }

    if (maturityFilter.indexOf("unrated") === -1) {
        document.getElementById("maturityUnrated").className = "filterOff";
    } else {
        document.getElementById("maturityUnrated").className = "unratedFilterOn";
    }
}

function displaySearchFieldsFilter() {
    if (seachedFieldsFilter.indexOf("name") === -1) {
        document.getElementById("searchFilterName").className = "fieldsSearchFilterOff";
    } else {
        document.getElementById("searchFilterName").className = "fieldsSearchFilterOn";
    }

    if (seachedFieldsFilter.indexOf("description") === -1) {
        document.getElementById("searchFilterDesc").className = "fieldsSearchFilterOff";
    } else {
        document.getElementById("searchFilterDesc").className = "fieldsSearchFilterOn";
    }
    
    if (seachedFieldsFilter.indexOf("owners") === -1) {
        document.getElementById("searchFilterOwners").className = "fieldsSearchFilterOff";
    } else {
        document.getElementById("searchFilterOwners").className = "fieldsSearchFilterOn";
    }
    
    if (seachedFieldsFilter.indexOf("tags") === -1) {
        document.getElementById("searchFilterTags").className = "fieldsSearchFilterOff";
    } else {
        document.getElementById("searchFilterTags").className = "fieldsSearchFilterOn";
    }

}

function filterSearch() {
    document.getElementById("clearBtn").style.display = "block";
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}

document.addEventListener("keyup", function(event) {
    if (event.keyCode === 13) {
        teleportUsingAddressBarValue(document.getElementById("search").value);
    }
});

function teleportUsingAddressBarValue(url) {
    var finalizedUrl = url;
    if (url.substr(0, 6).toLocaleLowerCase() !== "file:/" && 
        url.substr(0, 7).toLocaleLowerCase() !== "http://" && 
        url.substr(0, 8).toLocaleLowerCase() !== "https://" && 
        url.substr(0, 7).toLocaleLowerCase() !== "hifi://") {
            finalizedUrl = "hifi://" + url;
        }
    teleport("", finalizedUrl);
}

function clearSearch() {
    document.getElementById("search").value = "";
    document.getElementById("clearBtn").style.display = "none";
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}

function displayTab(tab) {
    currentListFormat = tab;
    
    const buttons = {
        "PLACES": "listFormatPlaces",
        "DOMAINS": "listFormatDomains",
        "REGIONS": "listFormatMetaverse",
        "BOOKMARKS": "listFormatBookmarks"
    };

    Object.values(buttons).forEach(id => {
        document.getElementById(id).disabled = false;
    });

    if (buttons[tab]) {
        document.getElementById(buttons[tab]).disabled = true;
    }
    
    if (tab === "BOOKMARKS") {
        bookmarkEditMode = false;
        document.getElementById("bookmarkEditMode").className = "bookmarkActionOff";
    }
    
    loadRecordsUpTo = NUMBER_OF_RECORDS_PER_LOAD;
    generateContent();
}


function openDetail(placeId) {
    for (var k=0; k < placeList.length; k++) {
        if (placeList[k].id === placeId) {
            var placeDetail = placeList[k];
            break;
        }
    }

    var pictureUrl = "";
    if (placeDetail.thumbnail === "") {
        pictureUrl = "icons/placeholder_" + placeDetail.metaverseRegion + ".jpg";
    } else {
        pictureUrl = placeDetail.thumbnail;
    }
    document.getElementById("placeDetail-image").style.backgroundImage = "url(" + pictureUrl + ")";
    document.getElementById("placeDetail-image").style.backgroundRepeat = "no-repeat"; 
    document.getElementById("placeDetail-image").style.backgroundPosition = "center center"; 
    document.getElementById("placeDetail-image").style.backgroundSize = "cover";

    document.getElementById("placeDetail-placeName").innerHTML = placeDetail.name;
    document.getElementById("placeDetail-managers").innerHTML = "By <br>&nbsp;&nbsp;&nbsp;&nbsp;" + placeDetail.managers;
    document.getElementById("placeDetail-description").innerHTML = placeDetail.description;

    var placeUrl = "hifi://" + placeDetail.name;
    if (placeDetail.metaverseRegion !== "local") {
        placeUrl = "hifi://" + placeDetail.address;
    }                
    document.getElementById("placeDetail-visitBtn-container").innerHTML = "<button id='placeDetail-visitBtn' onclick='teleport(" + '"' + placeDetail.id + '"' + ", " + '"' + placeUrl + '"' + "); return false;'>Visit</button>";
    document.getElementById("placeDetail-rezPortalBtn-container").innerHTML = "<button id='placeDetail-rezPortalBtn' onclick='rezPortal(" + '"' + placeDetail.name + '"' + ", " + '"' + placeUrl + '"' + ", " + '"' + placeDetail.id + '"' + "); return false;'>Portal</button>";
    document.getElementById("placeDetail-copyPlaceURLBtn-container").innerHTML = "<button id='placeDetail-copyPlaceURLBtn' onclick='copyPlaceURL(" + '"' + placeUrl + '"' + "); return false;'>Copy URL</button>";
    document.getElementById("placeDetail-maturity").innerHTML = placeDetail.maturity.toUpperCase();
    document.getElementById("placeDetail-maturity").className = placeDetail.maturity + "FilterOn placeMaturity";
    document.getElementById("placeDetail-domain").innerHTML = placeDetail.domain.toUpperCase();
    var placeAttendance = "" + placeDetail.place_attendance;
    if (placeDetail.place_attendance === -1) {
        placeAttendance = "-";
    }
    var userBlock = "<table class='detailUserCount'><tr>";
    userBlock += "<td class='detailUserCountHeader'>PLACE</td>";
    userBlock += "<td class='detailUserCountHeader'>DOMAIN</td>";
    userBlock += "</tr><tr>";
    userBlock += "<td class='detailUserCount'><font class='" + placeDetail.accessStatus + "'>" + placeAttendance + "</font></td>";
    userBlock += "<td class='detailUserCount'><font class='" + placeDetail.domainAccessStatus + "'>" + placeDetail.current_attendance + "</font></td>";
    userBlock += "</tr></table>";
    document.getElementById("placeDetail-users").innerHTML = userBlock;
    var capacity = "UNDEFINED";
    if (placeDetail.capacity !== 0) {
        capacity = placeDetail.capacity;
    }
    document.getElementById("placeDetail-capacity").innerHTML = "CAPACITY: <b>" + capacity + "</b>";
    document.getElementById("placeDetail-metaverse").innerHTML = "<font class='region-" + placeDetail.metaverseRegion.toUpperCase() + "'>" + placeDetail.metaverseServer + "</font>";
    document.getElementById("placeDetail-region").innerHTML = "<font class='region-" + placeDetail.metaverseRegion.toUpperCase() + "'>" + placeDetail.metaverseRegion.toUpperCase() + "</font>";

    document.getElementById("placeDetail").style.transform = "translateX(0%)";
}

function closeDetail() {
    document.getElementById("placeDetail").style.transform = "translateX(-100%)";
}

function sleepFor( milliseconds ){
    var now = new Date().getTime();
    while(new Date().getTime() < now + milliseconds){ /* do nothing */ } 
}                      

function addMS() {
    var msUrlToAdd = document.getElementById("addMS").value;
    if (msUrlToAdd.substr(0, 4).toLocaleLowerCase() === "http") {
        var message = {
            "channel": channel,
            "action": "ADD_MS",
            "metaverseUrl": msUrlToAdd
            };
        EventBridge.emitWebEvent(JSON.stringify(message));
        document.getElementById("reloading").innerHTML = "RELOADING...";
        sleepFor(210);
        reload();
    }
}

function escapeStringHTML(text) {
    // JSON.stringify will handle quotes and backslashes correctly so they won't break onclick.
    // Extra quotes aren't needed, because JSON.stringify includes those.
    return escapeHTML(JSON.stringify(text));
}

function escapeHTML(str) {
    return str
        .replace(/&/g, "&amp;")
        .replace(/</g, "&lt;")
        .replace(/>/g, "&gt;")
        .replace(/"/g, "&quot;")
        .replace(/'/g, "&#039;");
}

function truncateString(str, maxLength) {
    if (str.length > maxLength) {
        return str.slice(0, maxLength - 3) + "...";
    }
    return str;
}

displayMaturityFilter();
document.getElementById("clearBtn").style.display = "none";
document.getElementById("searchFiltersBar").style.display = "none";
document.getElementById("placesFiltersBar").style.display = "none";
document.getElementById("bookmarkToolBar").style.display = "none";
