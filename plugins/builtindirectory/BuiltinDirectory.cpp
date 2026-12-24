// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QJsonArray>
#include <QJsonObject>

#include "BuiltinDirectory.h"
#include "BuiltinDirectoryConfiguration.h"

namespace
{

const auto DefaultSelfLocationUid = NetworkObject::Uid( QStringLiteral("4e6396c4-4f33-4bc2-b9be-337172b4fcb3") );
const auto DefaultSelfComputerUid = NetworkObject::Uid( QStringLiteral("86e828ef-9134-4c61-8778-e6ae9e775a2f") );

QJsonArray defaultSelfNetworkObjects()
{
	return {
		NetworkObject( NetworkObject::Type::Location,
					   QStringLiteral("Lab"),
					   {},
					   {},
					   {},
					   DefaultSelfLocationUid ).toJson(),
		NetworkObject( NetworkObject::Type::Host,
					   QStringLiteral("Self"),
					   QStringLiteral("127.0.0.1"),
					   {},
					   {},
					   DefaultSelfComputerUid,
					   DefaultSelfLocationUid ).toJson()
	};
}

}


BuiltinDirectory::BuiltinDirectory(BuiltinDirectoryConfiguration& configuration, QObject* parent) :
	NetworkObjectDirectory(parent),
	m_configuration(configuration)
{
}



void BuiltinDirectory::update()
{
	m_configuration.reloadFromStore();

	auto networkObjects = m_configuration.networkObjects();
	if( networkObjects.isEmpty() )
	{
		networkObjects = defaultSelfNetworkObjects();
	}

	NetworkObjectUidList groupUids;

	for (const auto& networkObjectValue : networkObjects)
	{
		const NetworkObject networkObject(networkObjectValue.toObject());

		if (networkObject.type() == NetworkObject::Type::Location)
		{
			groupUids.append(networkObject.uid()); // clazy:exclude=reserve-candidates

			addOrUpdateObject(networkObject, rootObject());

			updateLocation(networkObject, networkObjects);
		}
	}

	removeObjects(rootObject(), [groupUids](const NetworkObject& object) {
		return object.type() == NetworkObject::Type::Location && groupUids.contains(object.uid()) == false;
	});
}



void BuiltinDirectory::updateLocation(const NetworkObject& locationObject, const QJsonArray& networkObjects)
{
	NetworkObjectUidList computerUids;

	for (const auto& networkObjectValue : networkObjects)
	{
		NetworkObject networkObject(networkObjectValue.toObject());

		if (networkObject.parentUid() == locationObject.uid())
		{
			computerUids.append(networkObject.uid()); // clazy:exclude=reserve-candidates
			addOrUpdateObject(networkObject, locationObject);
		}
	}

	removeObjects(locationObject, [computerUids](const NetworkObject& object) { return object.type() == NetworkObject::Type::Host && computerUids.contains(object.uid()) == false; });
}
