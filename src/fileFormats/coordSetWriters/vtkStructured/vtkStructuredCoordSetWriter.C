/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2011-2018 OpenFOAM Foundation
     \\/     M anipulation  |
-------------------------------------------------------------------------------
License
    This file is part of OpenFOAM.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.


\*---------------------------------------------------------------------------*/

#include "vtkStructuredCoordSetWriter.H"
#include "coordSet.H"
#include "OFstream.H"
#include "OSspecific.H"
#include "coordSetWriterMethods.H"
#include "addToRunTimeSelectionTable.H"
#include "SortableList.H"

// * * * * * * * * * * * * * * Static Data Members * * * * * * * * * * * * * //

namespace Foam
{
namespace coordSetWriters
{
    defineTypeName(vtkStructuredWriter);
    addToRunTimeSelectionTable(coordSetWriter, vtkStructuredWriter, word);
    addToRunTimeSelectionTable(coordSetWriter, vtkStructuredWriter, wordDict);
}
}


// * * * * * * * * * * * * * * * Local Functions * * * * * * * * * * * * * * //

namespace
{
    using namespace Foam;

    // Sorted unique values of a list (already rounded)
    scalarList uniqueSorted(const scalarList& vals)
    {
        scalarList s(vals);
        Foam::sort(s);
        DynamicList<scalar> u(s.size());
        forAll(s, i)
        {
            if (i == 0 || s[i] != s[i-1])
            {
                u.append(s[i]);
            }
        }
        return scalarList(std::move(u));
    }

    label sortedIndex(const scalarList& sortedVals, const scalar v)
    {
        const auto it =
            std::lower_bound(sortedVals.cbegin(), sortedVals.cend(), v);
        if (it == sortedVals.cend() || *it != v)
        {
            return -1;
        }
        return label(it - sortedVals.cbegin());
    }

    template<class Type>
    void writeValue(Ostream& os, const Type& val)
    {
        for (direction d = 0; d < pTraits<Type>::nComponents; ++d)
        {
            if (d) os << ' ';
            os << component(val, d);
        }
    }
}


// * * * * * * * * * * * * * Private Member Functions  * * * * * * * * * * * //

template<class Type>
void Foam::coordSetWriters::vtkStructuredWriter::writeStructured
(
    Ostream& os,
    const word& fieldName,
    const coordSet& pts,
    const Field<Type>& fld
) const
{
    const label n = pts.size();
    const scalar fac = Foam::pow(10.0, scalar(roundDigits_));

    scalarList px(n), py(n), pz(n);
    forAll(pts, i)
    {
        const point& p = pts[i];
        px[i] = std::round(fac*p.x())/fac;
        py[i] = std::round(fac*p.y())/fac;
        pz[i] = std::round(fac*p.z())/fac;
    }

    const scalarList ux(uniqueSorted(px));
    const scalarList uy(uniqueSorted(py));
    const scalarList uz(uniqueSorted(pz));

    const label nx = ux.size();
    const label ny = uy.size();
    const label nz = uz.size();

    const scalar dx = (nx > 1 ? ux[1] - ux[0] : 0);
    const scalar dy = (ny > 1 ? uy[1] - uy[0] : 0);
    const scalar dz = (nz > 1 ? uz[1] - uz[0] : 0);

    if (nx*ny*nz != n)
    {
        WarningInFunction
            << "Input points of set " << pts.name()
            << " are not structured?" << nl
            << "    nx, ny, nz: " << nx << ' ' << ny << ' ' << nz << nl
            << "    number of input points: " << n << nl
            << "    Missing points are written as zero." << endl;
    }

    // Map each sample to its structured (x fastest) index
    Field<Type> ordered(nx*ny*nz, Zero);
    forAll(pts, i)
    {
        const label ix = sortedIndex(ux, px[i]);
        const label iy = sortedIndex(uy, py[i]);
        const label iz = sortedIndex(uz, pz[i]);
        ordered[ix + nx*(iy + ny*iz)] = fld[i];
    }

    os  << "# vtk DataFile Version 3.0" << nl
        << pts.name() << nl
        << "ASCII" << nl
        << "DATASET STRUCTURED_POINTS" << nl
        << "DIMENSIONS " << nx << ' ' << ny << ' ' << nz << nl
        << "ORIGIN " << ux[0] << ' ' << uy[0] << ' ' << uz[0] << nl
        << "SPACING " << dx << ' ' << dy << ' ' << dz << nl
        << "POINT_DATA " << ordered.size() << nl
        << "FIELD attributes 1" << nl
        << fieldName << ' ' << label(pTraits<Type>::nComponents) << ' '
        << ordered.size() << " float" << nl;

    for (const Type& v : ordered)
    {
        writeValue(os, v);
        os << nl;
    }
}


template<class Type>
void Foam::coordSetWriters::vtkStructuredWriter::writePolyData
(
    Ostream& os,
    const word& fieldName,
    const UPtrList<const Field<Type>>& fieldPtrs
) const
{
    label nPoints = 0;
    for (const auto& pts : coords_)
    {
        nPoints += pts.size();
    }

    os  << "# vtk DataFile Version 2.0" << nl
        << coords_[0].name() << nl
        << "ASCII" << nl
        << "DATASET POLYDATA" << nl
        << "POINTS " << nPoints << " float" << nl;

    for (const auto& pts : coords_)
    {
        for (const point& p : pts)
        {
            os << p.x() << ' ' << p.y() << ' ' << p.z() << nl;
        }
    }

    if (useTracks_)
    {
        os  << "LINES " << coords_.size() << ' '
            << nPoints + coords_.size() << nl;
        label globalPti = 0;
        for (const auto& pts : coords_)
        {
            os << pts.size();
            forAll(pts, i)
            {
                os << ' ' << globalPti++;
            }
            os << nl;
        }
    }

    os  << "POINT_DATA " << nPoints << nl
        << "FIELD attributes 1" << nl
        << fieldName << ' ' << label(pTraits<Type>::nComponents) << ' '
        << nPoints << " float" << nl;

    forAll(fieldPtrs, tracki)
    {
        for (const Type& v : fieldPtrs[tracki])
        {
            writeValue(os, v);
            os << nl;
        }
    }
}


template<class Type>
Foam::fileName Foam::coordSetWriters::vtkStructuredWriter::writeTemplate
(
    const word& fieldName,
    const UPtrList<const Field<Type>>& fieldPtrs
)
{
    if (coords_.size() != fieldPtrs.size())
    {
        FatalErrorInFunction
            << "Attempted to write field: " << fieldName
            << " (" << fieldPtrs.size() << " entries) for "
            << coords_.size() << " sets" << nl
            << exit(FatalError);
    }

    // rootdir/<TIME>/<field>_setName.vtk
    const fileName outputFile = getFieldPrefixedPath(fieldName, "vtk");

    if (verbose_)
    {
        Info<< "Writing field " << fieldName << " to " << outputFile << endl;
    }

    // Called on master only (by sampledSets)
    if (!isDir(outputFile.path()))
    {
        mkDir(outputFile.path());
    }

    OFstream os(outputFile);
    os.precision(precision_);

    if (coords_.size() == 1 && !useTracks_)
    {
        writeStructured(os, fieldName, coords_[0], fieldPtrs[0]);
    }
    else
    {
        writePolyData(os, fieldName, fieldPtrs);
    }

    wroteGeom_ = true;
    return outputFile;
}


template<class Type>
Foam::fileName Foam::coordSetWriters::vtkStructuredWriter::writeTemplate
(
    const word& fieldName,
    const Field<Type>& values
)
{
    checkOpen();
    if (coords_.empty())
    {
        return fileName::null;
    }

    UPtrList<const Field<Type>> fieldPtrs(repackageFields(values));
    return writeTemplate(fieldName, fieldPtrs);
}


template<class Type>
Foam::fileName Foam::coordSetWriters::vtkStructuredWriter::writeTemplate
(
    const word& fieldName,
    const List<Field<Type>>& fieldValues
)
{
    checkOpen();
    if (coords_.empty())
    {
        return fileName::null;
    }
    useTracks_ = true;

    UPtrList<const Field<Type>> fieldPtrs(repackageFields(fieldValues));
    return writeTemplate(fieldName, fieldPtrs);
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

Foam::coordSetWriters::vtkStructuredWriter::vtkStructuredWriter()
:
    coordSetWriter(),
    precision_(IOstream::defaultPrecision()),
    roundDigits_(3)
{
    buffering_ = false;
}


Foam::coordSetWriters::vtkStructuredWriter::vtkStructuredWriter
(
    const dictionary& options
)
:
    coordSetWriter(options),
    precision_
    (
        options.getOrDefault("precision", IOstream::defaultPrecision())
    ),
    roundDigits_(options.getOrDefault<label>("roundDigits", 3))
{
    buffering_ = false;
}


Foam::coordSetWriters::vtkStructuredWriter::vtkStructuredWriter
(
    const coordSet& coords,
    const fileName& outputPath,
    const dictionary& options
)
:
    vtkStructuredWriter(options)
{
    open(coords, outputPath);
}


Foam::coordSetWriters::vtkStructuredWriter::vtkStructuredWriter
(
    const UPtrList<coordSet>& tracks,
    const fileName& outputPath,
    const dictionary& options
)
:
    vtkStructuredWriter(options)
{
    open(tracks, outputPath);
}


// * * * * * * * * * * * * * * * * Destructor  * * * * * * * * * * * * * * * //

Foam::coordSetWriters::vtkStructuredWriter::~vtkStructuredWriter()
{
    close();
}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

bool Foam::coordSetWriters::vtkStructuredWriter::buffering(const bool)
{
    return false;
}


Foam::fileName Foam::coordSetWriters::vtkStructuredWriter::path() const
{
    return getExpectedPath("vtk");
}


// Field writing methods
defineCoordSetWriterWriteFields(Foam::coordSetWriters::vtkStructuredWriter);


// ************************************************************************* //
